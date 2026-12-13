# Hardware Acceptance Checklist / Donanım Test Listesi

- [ ] Verify ESP32-S3 pinout (`SDA=8`, `SCL=9`, `XSHUT=5`) and compile `SmartCampusLocal.ino` for the selected board.
- [ ] Verify `SmartCampusLocal/config.h` and `campus_state.json` are excluded by `.gitignore`.
- [ ] Measure `XSHUT` voltage (`HIGH` while sampling, `LOW` during Deep Sleep via `gpio_hold_en`) and confirm VL53L0X standby current drops in sleep.
- [ ] Confirm `rtcSequence` increments and `rtcAlarmGate` remembers `EMPTY` / recovery state across Deep Sleep resets (`ALARM_CONFIRM_SAMPLES = 1`).
- [ ] Calibrate `THRESHOLD_FULL_MM` and `THRESHOLD_EMPTY_MM` on the physical toilet paper holder and soap dispenser (verify liquid reflections or test `XKC-Y25`).
- [ ] Verify `USE_STATIC_IP = true` connects to Wi-Fi within 2–3 seconds on wake and avoids DHCP timeout delays.
- [ ] Run `python server.py --port 8080`, power both `node-paper-1` and `node-soap-1`, and confirm both cards auto-register via `POST /api/push` and persist in `campus_state.json`.
- [ ] Verify dashboard filter buttons (`Tümü`, `Sabunluklar`, `Tuvalet Kağıtları`, `Kritik / Boş`) and `Gecikti` overdue badge when a node stays offline past `sleep_minutes + 3`.
- [ ] Verify Telegram empty and recovery notifications arrive once per state transition when `BOT_TOKEN` and `CHAT_ID` are configured.

Host-side tests validate `levelPercent`, `classifyDistance`, `AlarmGate` (`requiredSamples = 1` and `2`), `SensorBurst`, `estimateBatteryDays`, config schema compilation, `server.py` push/auto-discovery/persistence, `local_demo.py`, and `dashboard.h` synchronization.
