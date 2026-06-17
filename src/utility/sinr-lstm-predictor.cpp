/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2020 TELEMATICS LAB, Politecnico di Bari
 *
 * This file is part of 5G-air-simulator
 */

#include "sinr-lstm-predictor.h"
#include <iostream>
#include <sstream>

SinrLstmPredictor* SinrLstmPredictor::m_instance = nullptr;

SinrLstmPredictor::SinrLstmPredictor()
  : m_ready(false),
    m_env(nullptr),
    m_session(nullptr),
    m_trainMean(0.0),
    m_trainStd(1.0)
{
}

SinrLstmPredictor::~SinrLstmPredictor()
{
  if (m_session != nullptr)
    {
      delete m_session;
      m_session = nullptr;
    }
  if (m_env != nullptr)
    {
      delete m_env;
      m_env = nullptr;
    }
}

SinrLstmPredictor*
SinrLstmPredictor::Init()
{
  if (m_instance == nullptr)
    {
      m_instance = new SinrLstmPredictor();
      
      try
        {
          // Initialize ONNX Runtime environment
          m_instance->m_env = new Ort::Env(ORT_LOGGING_LEVEL_WARNING, "SinrLstm");
          
          // Set session options
          Ort::SessionOptions session_options;
          session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
          
          // Load the ONNX model from root of simulator
          const char* model_path = "best_sinr_lstm.onnx";
          
          m_instance->m_session = new Ort::Session(*m_instance->m_env, model_path, session_options);
          
          // Model is ready for inference
          m_instance->m_ready = true;
          std::cout << "[SinrLstmPredictor] Model loaded successfully from: " << model_path << std::endl;
        }
      catch (const Ort::Exception& e)
        {
          std::cerr << "[SinrLstmPredictor] ONNX Runtime Error: " << e.what() << std::endl;
          m_instance->m_ready = false;
          if (m_instance->m_session != nullptr)
            {
              delete m_instance->m_session;
              m_instance->m_session = nullptr;
            }
          if (m_instance->m_env != nullptr)
            {
              delete m_instance->m_env;
              m_instance->m_env = nullptr;
            }
        }
    }
  return m_instance;
}

SinrLstmPredictor*
SinrLstmPredictor::getInstance()
{
  return m_instance;
}

bool
SinrLstmPredictor::IsReady() const
{
  return m_ready && m_session != nullptr && m_env != nullptr;
}

vector<double>
SinrLstmPredictor::Normalize(const vector<double>& input, double mean, double std)
{
  vector<double> normalized;
  double eps = 1e-8;
  for (const auto& val : input)
    {
      normalized.push_back((val - mean) / (std + eps));
    }
  return normalized;
}

vector<double>
SinrLstmPredictor::PredictNextSinr(const vector<double>& history)
{
  vector<double> predictions;
  
  if (!IsReady())
    {
      std::cerr << "[SinrLstmPredictor] Predictor not ready for inference" << std::endl;
      return predictions;
    }
  
  if (history.size() < 120)
    {
      std::cerr << "[SinrLstmPredictor] History too short: " << history.size() << " < 120" << std::endl;
      return predictions;
    }
  
  try
    {
      // Extract normalization window: first 100 points
      vector<double> normalizationWindow(history.begin(), history.begin() + 100);
      
      // Compute mean and std of normalization window
      double mean = 0.0;
      double variance = 0.0;
      
      for (const auto& val : normalizationWindow)
        mean += val;
      mean /= normalizationWindow.size();
      
      for (const auto& val : normalizationWindow)
        variance += (val - mean) * (val - mean);
      variance /= normalizationWindow.size();
      double std = sqrt(variance);
      
      // Extract input sequence: points 100-119 (20 points)
      vector<double> inputSequence(history.begin() + 100, history.begin() + 120);
      
      // Normalize input using computed stats
      vector<double> normalizedInput = Normalize(inputSequence, mean, std);
      
      // Prepare input tensor for ONNX
      // Shape: [1, 20, 1] (batch_size=1, sequence_length=20, features=1)
      std::vector<float> input_data;
      for (const auto& val : normalizedInput)
        input_data.push_back((float)val);
      
      std::vector<int64_t> input_shape{1, 20, 1};

      
      // Create memory info for CPU
      Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
      
      // Create input tensor
      Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
          memory_info,
          input_data.data(), 
          input_data.size(),
          input_shape.data(), 
          input_shape.size());
      
      // Get input/output names
      const char* input_names[] = {"input_lstm"};
      const char* output_names[] = {"Identity:0"};
      
      // Run inference
      std::vector<Ort::Value> output_tensors = m_instance->m_session->Run(
          Ort::RunOptions{nullptr},
          input_names,
          &input_tensor,
          1,
          output_names,
          1);
      
      // Extract predictions from output tensor
      if (output_tensors.empty())
        {
          std::cerr << "[SinrLstmPredictor] No output from model" << std::endl;
          return predictions;
        }
      
      float* output_data = output_tensors[0].GetTensorMutableData<float>();
      std::vector<int64_t> output_shape = output_tensors[0].GetTensorTypeAndShapeInfo().GetShape();
      
      // Output shape should be [1, 5] or [5]
      int num_predictions = (output_shape.size() > 1) ? output_shape[1] : output_shape[0];
      
      // Denormalize predictions and return
      for (int i = 0; i < num_predictions && i < 5; ++i)
        {
          double denormalized = output_data[i] * std + mean;
          predictions.push_back(denormalized);
        }
      
      if (predictions.size() < 5)
        {
          std::cerr << "[SinrLstmPredictor] Warning: Got " << predictions.size() 
                    << " predictions, expected 5" << std::endl;
        }
    }
  catch (const Ort::Exception& e)
    {
      std::cerr << "[SinrLstmPredictor] Inference error: " << e.what() << std::endl;
      return predictions;  // Empty vector on error
    }
  catch (const std::exception& e)
    {
      std::cerr << "[SinrLstmPredictor] Standard exception: " << e.what() << std::endl;
      return predictions;
    }
  
  return predictions;
}
