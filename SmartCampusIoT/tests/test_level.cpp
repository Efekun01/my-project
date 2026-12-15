#include <cassert>
#include <cstring>
#include <iostream>
#include "../SmartCampusLocal/level.h"
#include "../SmartCampusLocal/config.example.h"

int main() {
  // Verify V2 config.example.h provides all fields required by SmartCampusLocal.ino.
  static_assert(SENSOR_MODE == SENSOR_VL53L0X, "Expected VL53L0X default for paper config");
  static_assert(THRESHOLD_EMPTY_MM > THRESHOLD_FULL_MM, "Invalid calibration");
  assert(DEVICE_ID[0] != '\0');
  assert(ITEM_CATEGORY[0] != '\0');
  assert(ITEM_NAME[0] != '\0');
  assert(MDNS_HOST[0] != '\0');
  assert(LOCATION[0] != '\0');
  assert(DASHBOARD_PUSH_URL[0] != '\0');
  assert(VL53L0X_XSHUT_PIN == 5);
  assert(LIQUID_SENSOR_PIN == -1);
  assert(LIQUID_POWER_PIN == -1);
  assert(!LIQUID_USE_INTERNAL_PULLUP);
  assert(LIQUID_DETECTED_HIGH);
  assert(SLEEP_MINUTES == 15);
  assert(ALARM_CONFIRM_SAMPLES == 1);
  assert(LOCAL_WEB_WINDOW_MS == 0);
  assert(!USE_STATIC_IP);
  assert(STATIC_IP[3] == 201);
  assert(GATEWAY_IP[3] == 1);
  assert(SUBNET_MASK[0] == 255);
  assert(DNS_IP[0] == 8);

  // Sensor type text, non-contact liquid classification, and dual-sensor fusion.
  assert(std::strcmp(sensorTypeText(SENSOR_VL53L0X), "vl53l0x") == 0);
  assert(std::strcmp(sensorTypeText(SENSOR_LIQUID_NONCONTACT), "liquid_noncontact") == 0);
  assert(std::strcmp(sensorTypeText(SENSOR_DUAL), "dual_vl53l0x_xkc") == 0);
  assert(classifyLiquid(true) == STATUS_FULL);
  assert(classifyLiquid(false) == STATUS_EMPTY);
  assert(liquidLevelPercent(true) == 100);
  assert(liquidLevelPercent(false) == 0);

  // Dual-sensor fusion (VL53L0X + XKC-Y25-V) for soap station.
  DualReading fusedNormal = fuseSoapSensors(true, 100, 70, 130, true, true);
  assert(fusedNormal.valid && fusedNormal.status == STATUS_MEDIUM && fusedNormal.percent == 50 && !fusedNormal.liquidOverride);

  DualReading fusedEmptyOverride = fuseSoapSensors(true, 75, 70, 130, true, false);
  assert(fusedEmptyOverride.valid && fusedEmptyOverride.status == STATUS_EMPTY && fusedEmptyOverride.percent == 0 && fusedEmptyOverride.liquidOverride);

  DualReading fusedClearLiquidOverride = fuseSoapSensors(true, 140, 70, 130, true, true);
  assert(fusedClearLiquidOverride.valid && fusedClearLiquidOverride.status == STATUS_MEDIUM && fusedClearLiquidOverride.percent == 10 && fusedClearLiquidOverride.liquidOverride);

  DualReading fusedVlFailPresent = fuseSoapSensors(false, -1, 70, 130, true, true);
  assert(fusedVlFailPresent.valid && fusedVlFailPresent.status == STATUS_FULL && fusedVlFailPresent.percent == 100);

  DualReading fusedVlFailEmpty = fuseSoapSensors(false, -1, 70, 130, true, false);
  assert(fusedVlFailEmpty.valid && fusedVlFailEmpty.status == STATUS_EMPTY && fusedVlFailEmpty.percent == 0);

  DualReading fusedLiqFail = fuseSoapSensors(true, 85, 70, 130, false, false);
  assert(fusedLiqFail.valid && fusedLiqFail.status == STATUS_MEDIUM && fusedLiqFail.percent == 75);

  DualReading fusedBothFail = fuseSoapSensors(false, -1, 70, 130, false, false);
  assert(!fusedBothFail.valid && fusedBothFail.status == STATUS_UNKNOWN && fusedBothFail.percent == -1);

  // Level percentage and classification boundaries.
  assert(levelPercent(-1, 70, 130) == -1);
  assert(levelPercent(50, 70, 130) == 100);
  assert(levelPercent(70, 70, 130) == 100);
  assert(levelPercent(85, 70, 130) == 75);
  assert(levelPercent(100, 70, 130) == 50);
  assert(levelPercent(115, 70, 130) == 25);
  assert(levelPercent(130, 70, 130) == 0);
  assert(levelPercent(190, 70, 130) == 0);
  assert(classifyDistance(70, 70, 130) == STATUS_FULL);
  assert(classifyDistance(71, 70, 130) == STATUS_MEDIUM);
  assert(classifyDistance(129, 70, 130) == STATUS_MEDIUM);
  assert(classifyDistance(130, 70, 130) == STATUS_EMPTY);
  assert(classifyDistance(-1, 70, 130) == STATUS_UNKNOWN);

  // AlarmGate default mode (requiredSamples = 2).
  AlarmGate a;
  assert(a.update(STATUS_FULL) == 0);
  assert(a.update(STATUS_FULL) == 0);
  assert(a.update(STATUS_EMPTY) == 0);
  assert(a.update(STATUS_EMPTY) == 1);
  assert(a.update(STATUS_EMPTY) == 0);
  assert(a.update(STATUS_UNKNOWN) == 0);
  assert(a.update(STATUS_FULL) == 0);
  assert(a.update(STATUS_EMPTY) == 0);
  assert(a.update(STATUS_MEDIUM) == 0);
  assert(a.update(STATUS_MEDIUM) == 2);
  assert(a.update(STATUS_FULL) == 0);
  assert(a.update(STATUS_FULL) == 0);

  // AlarmGate Deep Sleep mode (requiredSamples = 1).
  AlarmGate sleepGate;
  assert(sleepGate.update(STATUS_FULL, 1) == 0);
  assert(sleepGate.update(STATUS_UNKNOWN, 1) == 0);
  assert(sleepGate.update(STATUS_EMPTY, 1) == 1);
  assert(sleepGate.update(STATUS_EMPTY, 1) == 0);
  assert(sleepGate.update(STATUS_UNKNOWN, 1) == 0);
  assert(sleepGate.update(STATUS_MEDIUM, 1) == 2);
  assert(sleepGate.update(STATUS_FULL, 1) == 0);

  // Initial empty on boot in Deep Sleep mode.
  AlarmGate bootEmpty;
  assert(bootEmpty.update(STATUS_EMPTY, 1) == 1);

  // 5-sample median SensorBurst.
  SensorBurst burst;
  assert(!burst.ready());
  burst.record(false, 120);
  burst.record(false, 80);
  burst.record(false, 100);
  burst.record(false, 95);
  burst.record(false, 110);
  assert(burst.ready());
  assert(!burst.allI2cFailed());
  assert(burst.median() == 100);

  burst.reset();
  assert(!burst.ready());
  burst.record(false, 0);
  burst.record(true, 90);
  burst.record(false, 115);
  burst.record(false, 2500);
  burst.record(false, 85);
  assert(burst.ready());
  assert(!burst.allI2cFailed());
  assert(burst.median() == 115);

  burst.reset();
  for (int i = 0; i < SensorBurst::CAPACITY; ++i) {
    burst.record(false, -1);
  }
  assert(burst.ready());
  assert(!burst.allI2cFailed());
  assert(burst.median() == -1);

  burst.reset();
  for (int i = 0; i < SensorBurst::CAPACITY; ++i) {
    burst.record(true, 100);
  }
  assert(burst.ready());
  assert(burst.allI2cFailed());
  assert(burst.median() == -1);

  // 5-sample majority vote LiquidBurst (XKC-Y25).
  LiquidBurst lq;
  assert(!lq.ready());
  lq.record(true);
  lq.record(false);
  lq.record(true);
  lq.record(false);
  lq.record(true);
  assert(lq.ready());
  assert(lq.liquidDetected());
  lq.record(false); // Extra sample beyond CAPACITY is ignored.
  assert(lq.sampleCount == LiquidBurst::CAPACITY);

  lq.reset();
  assert(!lq.ready());
  lq.record(false);
  lq.record(true);
  lq.record(false);
  lq.record(true);
  lq.record(false);
  assert(lq.ready());
  assert(!lq.liquidDetected());

  // Deep Sleep battery runtime estimation (2 x 2500 mAh Li-ion = 4000 mAh usable at 80% DoD).
  double devkitPaperDays = estimateBatteryDays(4000.0, 1.50, 115.0, 3.5, 15);
  double devkitSoapDays = estimateBatteryDays(4000.0, 1.50, 115.0, 3.5, 30);
  double pcbPaperDays = estimateBatteryDays(4000.0, 0.16, 115.0, 3.5, 15);
  double pcbSoapDays = estimateBatteryDays(4000.0, 0.15, 115.0, 3.5, 30);
  assert(devkitPaperDays > 84.0 && devkitPaperDays < 87.0);
  assert(devkitSoapDays > 95.0 && devkitSoapDays < 98.0);
  assert(pcbPaperDays > 272.0 && pcbPaperDays < 277.0);
  assert(pcbSoapDays > 444.0 && pcbSoapDays < 449.0);
  assert(estimateBatteryDays(4000.0, 1.50, 115.0, 3.5, 0) == 0.0);
  assert(estimateBatteryDays(0.0, 1.50, 115.0, 3.5, 15) == 0.0);

  std::cout << "All C++ unit tests passed.\n";
  return 0;
}
