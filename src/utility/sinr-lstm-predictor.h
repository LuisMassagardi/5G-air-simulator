/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2020 TELEMATICS LAB, Politecnico di Bari
 *
 * This file is part of 5G-air-simulator
 *
 * 5G-air-simulator is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation;
 *
 * 5G-air-simulator is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 5G-air-simulator; if not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Telematics Lab <telematics-dev@poliba.it>
 */

#ifndef SINR_LSTM_PREDICTOR_H_
#define SINR_LSTM_PREDICTOR_H_

#include <vector>
#include <string>
#include <cmath>
#include <onnxruntime_cxx_api.h>

using namespace std;

/*
 * SinrLstmPredictor
 *
 * Singleton class that predicts future SINR values based on historical SINR sequence.
 * Currently a stub implementation; can be extended with ML model integration later.
 *
 * Usage:
 *   SinrLstmPredictor* predictor = SinrLstmPredictor::Init();
 *   vector<double> history = {... SINR values ...};
 *   vector<double> predictions = predictor->PredictNextSinr(history);
 */

class SinrLstmPredictor
{
public:
  /*
   * Initialize the singleton instance.
   * Returns the singleton or nullptr on failure.
   */
  static SinrLstmPredictor* Init();

  /*
   * Get singleton instance. Returns nullptr if Init() was not called.
   */
  static SinrLstmPredictor* getInstance();

  virtual ~SinrLstmPredictor();

  /*
   * Predict future SINR values from history.
   *
   * @param history: vector of historical effective-SINR values (dB)
   * @return: vector of predicted SINR values, or empty vector on error
   */
  vector<double> PredictNextSinr(const vector<double>& history);

  /*
   * Check if the predictor is ready for inference.
   */
  bool IsReady() const;

private:
  SinrLstmPredictor();
  static SinrLstmPredictor* m_instance;
  bool m_ready;
  
  // ONNX Runtime session and environment
  Ort::Env* m_env;
  Ort::Session* m_session;
  
  // Normalization stats from training data
  double m_trainMean;
  double m_trainStd;
  
  // Helper method to normalize input
  vector<double> Normalize(const vector<double>& input, double mean, double std);
};

#endif /* SINR_LSTM_PREDICTOR_H_ */

