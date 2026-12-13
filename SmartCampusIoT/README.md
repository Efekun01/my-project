# Smart Campus IoT — Deep-Sleep Multi-Node Restroom Monitoring

ESP32-S3 based, battery-powered IoT fleet for monitoring campus restroom consumables (**Toilet Paper** and **Liquid Soap**) with VL53L0X Time-of-Flight sensors, hardware XSHUT power cutoff, Deep Sleep + Static IP fast wake, optional Telegram alerts, and a central auto-discovery Turkish fleet dashboard (`server.py`).

## Architecture (V2 Fleet + Deep Sleep)

```mermaid
flowchart LR
  S1[VL53L0X + XSHUT] -->|I2C + GPIO 5| E1[ESP32-S3 #1 node-paper-1]
  S2[VL53L0X / XKC-Y25] -->|I2C / GPIO| E2[ESP32-S3 #2 node-soap-1]
  E1 -->|HTTP POST /api/push| SRV[server.py + campus_state.json]
  E2 -->|HTTP POST /api/push| SRV
  SRV -->|/api/state| UI[Auto-Discovery Fleet Dashboard]
  E1 -.->|HTTPS / TLS| TG[Telegram Bot API]
  E2 -.->|HTTPS / TLS| TG
```

- **Wake Cycle:** `SmartCampusLocal.ino` executes the entire cycle inside `setup()` (`loop()` stays empty): wake VL53L0X via `XSHUT`, read 5-sample median (`SensorBurst`), cut `XSHUT` low (`gpio_hold_en`), check `RTC_DATA_ATTR AlarmGate`, fast-connect Wi-Fi with Static IP, push JSON to `server.py` (`POST /api/push`), optionally send Telegram alert, and sleep (`15 min` paper / `30 min` soap + `0–14 s` random jitter).
- **Why HTTP Push instead of MQTT:** Nodes sleep > 99% of the time and transmit a single one-way reading per wake. Direct HTTP POST with Static IP avoids Mosquitto broker setup, persistent TCP sessions, and keep-alive overhead while keeping active Wi-Fi time to roughly 3 seconds.

## Pinout (ESP32-S3 Defaults)

| Sensor Pin | ESP32-S3 Pin | Role |
|---|---|---|
| `VIN` | `3V3` | 3.3 V supply |
| `GND` | `GND` | Common ground |
| `SDA` | `GPIO 8` | I2C data line |
| `SCL` | `GPIO 9` | I2C clock line |
| `XSHUT` | `GPIO 5` | Hardware sleep power cutoff (`VL53L0X_XSHUT_PIN`) |

> **Liquid Soap Sensing:** Transparent or glossy liquid soap can produce unreliable optical reflections on a VL53L0X. Calibrate physically on your dispenser, or evaluate an opaque float / external non-contact capacitive sensor (`XKC-Y25`: `VCC -> 3V3/5V`, `GND -> GND`, `OUT -> Digital GPIO 4`).

## Prototype BOM & Estimated Node Cost

| Component | Est. USD | Est. TRY |
|---|---:|---:|
| ESP32-S3 N8R2 Dev Board | $6.00 | 210 TL |
| VL53L0X ToF Sensor | $3.00 | 105 TL |
| 18650 Battery, Holder & TP4056 | $4.50 | 160 TL |
| 3D Printed PLA Enclosure & Wires | $2.00 | 70 TL |
| **Total Per Node** | **$15.50** | **545 TL** |

*(Optional XKC-Y25 liquid sensor adds roughly $5 / 175 TL for soap nodes; zero monthly cloud costs.)*

## Deep Sleep Battery Life Estimate

Assuming a 3000 mAh 18650 cell (`2400 mAh` usable), `3.5 s` active wake at `115 mA`:

| Configuration | Wake Period | Avg Current | Estimated Runtime |
|---|---|---:|---:|
| Devkit Paper Node (`1.50 mA` sleep) | Every 15 min | 1.95 mA | ~51 days |
| Devkit Soap Node (`1.50 mA` sleep) | Every 30 min | 1.72 mA | ~58 days |
| Low-Power PCB Paper Node (`0.16 mA` sleep) | Every 15 min | 0.60 mA | ~165 days |
| Low-Power PCB Soap Node (`0.15 mA` sleep) | Every 30 min | 0.37 mA | ~265 days |

## Firmware & Central Server Setup

1. Install **esp32 by Espressif Systems**, **Adafruit VL53L0X**, **UniversalTelegramBot**, and **ArduinoJson** in Arduino IDE.
2. In `SmartCampusLocal/`, copy `config.example.h` (ESP32 #1 Paper) or `config.soap.example.h` (ESP32 #2 Soap) to `config.h` (git-ignored). Set `WIFI_SSID`, `WIFI_PASS`, `DASHBOARD_PUSH_URL` (your server PC LAN IP from `ipconfig`), and `USE_STATIC_IP = true` with unique `STATIC_IP`.
3. Start the central fleet server on your PC / Raspberry Pi:

```sh
python server.py --port 8080
```

4. Flash `SmartCampusLocal/SmartCampusLocal.ino` onto each ESP32-S3. Devices automatically appear in the dashboard at `http://localhost:8080` as soon as they wake and push.

## Offline Demo (No Hardware Needed)

From `SmartCampusIoT/`, run:

```sh
python local_demo.py
```

(Or double-click `BASLAT.bat` on Windows.) Open `http://127.0.0.1:8080` to preview the multi-node auto-discovery dashboard with category filters (`Tümü`, `Sabunluklar`, `Tuvalet Kağıtları`, `Kritik / Boş`).

## Update the UI

Edit `dashboard.html`, then run:

```sh
python tools/embed_dashboard.py
```

## Tests

From `SmartCampusIoT/`:

```sh
python -m unittest discover -s tests -p "test_*.py" -v
cl /nologo /EHsc /std:c++17 /W4 /Fe:test_level.exe tests\test_level.cpp && test_level.exe
```

See `docs/TEST-CHECKLIST.md` for hardware validation checks. Never commit `SmartCampusLocal/config.h` or `campus_state.json`.
