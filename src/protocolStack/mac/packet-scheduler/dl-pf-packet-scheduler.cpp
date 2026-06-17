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

#include "dl-pf-packet-scheduler.h"
#include "../mac-entity.h"
#include "../../packet/Packet.h"
#include "../../packet/packet-burst.h"
#include "../../../device/NetworkNode.h"
#include "../../../flows/radio-bearer.h"
#include "../../../protocolStack/rrc/rrc-entity.h"
#include "../../../flows/application/Application.h"
#include "../../../device/GNodeB.h"
#include "../../../protocolStack/mac/AMCModule.h"
#include "../../../phy/phy.h"
#include "../../../core/spectrum/bandwidth-manager.h"
#include "../../../core/idealMessages/ideal-control-messages.h"
#include "../../../device/UserEquipment.h"
#include "../../../utility/sinr-lstm-predictor.h"

DL_PF_PacketScheduler::DL_PF_PacketScheduler()
{
  SetMacEntity (nullptr);
  CreateFlowsToSchedule ();
}

DL_PF_PacketScheduler::~DL_PF_PacketScheduler()
{
  Destroy ();
}


double
DL_PF_PacketScheduler::ComputeSchedulingMetric (RadioBearer *bearer, double spectralEfficiency, int subChannel)
{
  /*
   * For the PF scheduler the metric is computed
   * as follows:
   *
   * metric = spectralEfficiency / averageRate
   */

  double metric = (spectralEfficiency * 180000.)
                  /
                  bearer->GetAverageTransmissionRate();

  UserEquipment* ue = (UserEquipment*)bearer->GetDestination();
  GNodeB::UserEquipmentRecord* ueRecord = ue->GetTargetNodeRecord();

  if (ueRecord != nullptr)
    {
      vector<double> sinrHistory = ueRecord->GetEffectiveSinrHistory();
      int historySize = ueRecord->GetEffectiveSinrHistorySize();

      //  Só aplica peso da previsão se tivermos histórico suficiente (120 pontos: 100 para normalização + 20 input)
      if (historySize >= 120)
        {
          SinrLstmPredictor* predictor = SinrLstmPredictor::getInstance();
          if (predictor != nullptr && predictor->IsReady())
            {
              vector<double> predictions = predictor->PredictNextSinr(sinrHistory);
              
              if (!predictions.empty())
                {
                  // Sinr médio previsto 
                  double avgPredictedSinr = 0.0;
                  for (const auto& p : predictions)
                    avgPredictedSinr += p;
                  avgPredictedSinr /= predictions.size();

                  //  Sinr Atual (ultimo valor do histórico) 
                  double currentSinr = sinrHistory.back();

                  if (currentSinr > 1e-8)  // Evita divisão por zero
                    {
                      // Support declining channels (fairness-focused)
                      // If SINR is declining (negative slope), boost metric to help user
                      // If SINR is improving (positive slope), reduce boost slightly
                      double slope = (avgPredictedSinr - currentSinr) / currentSinr;
                      double boostFactor = 1.0 - slope * 0.5;
                      metric *= boostFactor;
                    }
                }
            }
        }
    }

  return metric;
}

