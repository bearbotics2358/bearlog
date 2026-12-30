#ifndef __FRC_ROBORIO__

#include <atomic>

#include <frc/simulation/SimHooks.h>
#include <hal/simulation/CanData.h>
#include <networktables/NetworkTableInstance.h>

#include "bearlog/bearlog.h"
#include "gtest/gtest.h"

TEST(BearLogTest, LogsCanStatusWithoutPowerDistribution) {
  using Options = BearLogOptions;
  std::atomic<int> reads{0};
  frc::sim::PauseTiming();
  const int uid = HALSIM_RegisterCanGetCANStatusCallback(
      [](const char*, void* param, float* utilization, uint32_t* off,
         uint32_t* full, uint32_t* rx, uint32_t* tx, int32_t* status) {
        ++*static_cast<std::atomic<int>*>(param);
        *utilization = 0.375f;
        *off = 2;
        *full = 3;
        *rx = 5;
        *tx = 7;
        *status = 0;
      },
      &reads);

  auto can = nt::NetworkTableInstance::GetDefault().GetTable("/Robot/SystemStats/CAN");
  BearLog::DeletePdh();
  BearLog::SetOptions(Options{});
  frc::sim::StepTiming(25_ms);
  EXPECT_EQ(reads.load(), 0);

  BearLog::SetOptions(Options{Options::NTPublish::Yes, Options::LogWithNTPrefix::Yes,
                              Options::LogExtras::Yes});
  frc::sim::StepTiming(25_ms);
  EXPECT_EQ(reads.load(), 1);
  EXPECT_DOUBLE_EQ(can->GetEntry("BusUtilization").GetDouble(-1), 0.375);
  EXPECT_EQ(can->GetEntry("BusOffCount").GetInteger(-1), 2);
  EXPECT_EQ(can->GetEntry("TxFullCount").GetInteger(-1), 3);
  EXPECT_EQ(can->GetEntry("ReceiveErrorCount").GetInteger(-1), 5);
  EXPECT_EQ(can->GetEntry("TransmitErrorCount").GetInteger(-1), 7);

  BearLog::SetOptions(Options{});
  frc::sim::StepTiming(50_ms);
  EXPECT_EQ(reads.load(), 1);
  HALSIM_CancelCanGetCANStatusCallback(uid);
  frc::sim::ResumeTiming();
}

#endif
