#include <cassert>
#include <iostream>
#include "../SmartCampusLocal/level.h"
#include "../SmartCampusLocal/config.example.h"

int main() {
  // Verify V2 config.example.h provides all fields required by SmartCampusLocal.ino.
  static_assert(THRESHOLD_EMPTY_MM > THRESHOLD_FULL_MM, "Invalid calibration");
  assert(DEVICE_ID[0] != '\0');
  assert(ITEM_CATEGORY[0] != '\0');
  assert(ITEM_NAME[0] != '\0');
  assert(MDNS_HOST[0] != '\0');
  assert(LOCATION[0] != '\0');
  assert(DASHBOARD_PUSH_URL[0] != '\0');
  assert(VL53L0X_XSHUT_PIN == 5);
  assert(SLEEP_MINUTES == 15);
  assert(ALARM_CONFIRM_SAMPLES == 1);
  assert(LOCAL_WEB_WINDOW_MS == 0);
  assert(!USE_STATIC_IP);
  assert(STATIC_IP[3] == 201);
  assert(GATEWAY_IP[3] == 1);
  assert(SUBNET_MASK[0] == 255);
  assert(DNS_IP[0] == 8);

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

  // Deep Sleep battery runtime estimation.
  double devkitPaperDays = estimateBatteryDays(2400.0, 1.50, 115.0, 3.5, 15);
  double devkitSoapDays = estimateBatteryDays(2400.0, 1.50, 115.0, 3.5, 30);
  double pcbPaperDays = estimateBatteryDays(2400.0, 0.16, 115.0, 3.5, 15);
  double pcbSoapDays = estimateBatteryDays(2400.0, 0.15, 115.0, 3.5, 30);
  assert(devkitPaperDays > 50.0 && devkitPaperDays < 53.0);
  assert(devkitSoapDays > 57.0 && devkitSoapDays < 60.0);
  assert(pcbPaperDays > 160.0 && pcbPaperDays < 170.0);
  assert(pcbSoapDays > 260.0 && pcbSoapDays < 275.0);
  assert(estimateBatteryDays(2400.0, 1.50, 115.0, 3.5, 0) == 0.0);
  assert(estimateBatteryDays(0.0, 1.50, 115.0, 3.5, 15) == 0.0);

  std::cout << "All C++ unit tests passed.\n";
  return 0;
}
