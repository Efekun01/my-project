# Hardware Acceptance Checklist / Donanım Test Listesi

- [ ] Verify ESP32-S3-DevKitC pinout (`SDA=8`, `SCL=9`, `XSHUT=5`, `LIQUID_SENSOR_PIN=4`) and compile `SmartCampusLocal.ino` for the selected board.
- [ ] Verify `SmartCampusLocal/config.h` and `campus_state.json` are excluded by `.gitignore`.
- [ ] Confirm dual `2 x 2500 mAh Li-ion` battery pack wiring and voltage regulation on both stations before field mounting.
- [ ] Measure `XSHUT` voltage (`HIGH` while sampling, `LOW` during Deep Sleep via `gpio_hold_en`) and confirm VL53L0X standby current drops in sleep.
- [ ] On soap station (`SENSOR_MODE = 2`), verify `XKC-Y25-V` `VCC = 5V` and direct `3.3V` digital `OUT` on `GPIO 4`.
- [ ] Verify dual-sensor fusion (`fuseSoapSensors`): when `XKC-Y25-V` detects NO liquid, confirm dashboard/Telegram immediately report `EMPTY` (`0%`) even if `VL53L0X` reads close reflections; when `XKC-Y25-V` detects liquid but `VL53L0X` reads `>= 130 mm`, confirm floor override (`10%`, `MEDIUM`).
- [ ] Confirm `rtcSequence` increments and `rtcAlarmGate` remembers `EMPTY` / recovery state across Deep Sleep resets (`ALARM_CONFIRM_SAMPLES = 1`).
- [ ] Calibrate `THRESHOLD_FULL_MM` (70 mm) and `THRESHOLD_EMPTY_MM` (130 mm) on both the toilet paper holder and soap dispenser.
- [ ] Verify `USE_STATIC_IP = true` connects to Wi-Fi quickly on wake, and confirm `SLEEP_MINUTES = 1` for live demo vs `15` / `30` min normal deployment.
- [ ] Run `python server.py --port 8080`, power both `node-paper-1` and `node-soap-1`, and confirm both cards auto-register via `POST /api/push` and persist in `campus_state.json`.
- [ ] Verify `SmartCampusLocal/dashboard.h` (`extern` declaration) and `SmartCampusLocal/dashboard.cpp` stay synchronized via `python tools/embed_dashboard.py`.
- [ ] Verify Telegram empty and recovery notifications arrive once per state transition when `BOT_TOKEN` and `CHAT_ID` are configured.

Host-side tests validate `levelPercent`, `classifyDistance`, `fuseSoapSensors`, `AlarmGate` (`requiredSamples = 1` and `2`), `SensorBurst`, `LiquidBurst`, `estimateBatteryDays` (`4000 mAh`), config schema compilation, `server.py` push/auto-discovery/persistence, `local_demo.py`, and `dashboard.h`/`dashboard.cpp` synchronization.
