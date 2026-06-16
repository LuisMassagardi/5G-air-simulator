/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2020 TELEMATICS LAB, Politecnico di Bari
 *
 * This file is part of 5G-air-simulator
 */

#include "sinr-lstm-predictor.h"
#include <iostream>

SinrLstmPredictor* SinrLstmPredictor::m_instance = nullptr;

SinrLstmPredictor::SinrLstmPredictor()
  : m_ready(true)
{
}

SinrLstmPredictor::~SinrLstmPredictor()
{
}

SinrLstmPredictor*
SinrLstmPredictor::Init()
{
  if (m_instance == nullptr)
    {
      m_instance = new SinrLstmPredictor();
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
  return m_ready;
}

vector<double>
SinrLstmPredictor::PredictNextSinr(const vector<double>& history)
{
  vector<double> predictions;

  if (history.empty())
    {
      return predictions;
    }

  // Stub: return average of last 5 values as simple prediction
  double sum = 0.0;
  int count = 0;
  for (int i = (int)history.size() - 1; i >= 0 && count < 5; --i, ++count)
    {
      sum += history[i];
    }
  
  double average = sum / count;
  
  // Return 5 predicted values (all same for now)
  for (int i = 0; i < 5; ++i)
    {
      predictions.push_back(average);
    }

  return predictions;
}
