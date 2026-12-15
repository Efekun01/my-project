# Smart Campus IoT — Deep-Sleep Multi-Node Restroom Monitoring

ESP32-S3-DevKitC based, dual-battery IoT fleet for monitoring campus restroom consumables (**Toilet Paper** via `VL53L0X` ToF laser distance and **Liquid Soap** via dual simultaneous `VL53L0X` + `XKC-Y25-V` non-contact capacitive liquid sensing), with hardware power gating (`XSHUT`), Deep Sleep duty cycling, local HTTP/JSON push, optional Telegram alerts, and an auto-discovery Turkish fleet dashboard (`server.py`).

- **University:** Çukurova University, Faculty of Engineering, Department of Electrical and Electronics Engineering
- **Course:** EEE-415 – Introduction to Internet of Things
- **Team Members:** Azra Şahin, Heval Taşkıran, Mehmet Efe Afşar, Rıza Hakan Kayıran
- **Date:** December 2026
- **Authoritative Spec:** [`IOT_Rapor.docx`](IOT_Rapor.docx)

## Architecture (V2 Fleet + Deep Sleep)

```mermaid
flowchart LR
  S1[VL53L0X + XSHUT] -->|I2C GPIO 8/9 + GPIO 5| E1[ESP32-S3-DevKitC #1 node-paper-1]
  S2A[VL53L0X Top Lid] -->|I2C GPIO 8/9 + GPIO 5| E2[ESP32-S3-DevKitC #2 node-soap-1]
  S2B[XKC-Y25-V Side Wall] -->|3.3V OUT to GPIO 4| E2
  E1 -->|HTTP POST /api/push| SRV[server.py + campus_state.json]
  E2 -->|HTTP POST /api/push| SRV
  SRV -->|/api/state| UI[Auto-Discovery Fleet Dashboard]
  E1 -.->|HTTPS / TLS| TG[Telegram Bot API]
  E2 -.->|HTTPS / TLS| TG
```

- **Wake Cycle:** `SmartCampusLocal.ino` executes the entire cycle inside `setup()` (`loop()` stays empty): wake active sensors, acquire a 5-sample `SensorBurst` median (VL53L0X) and 5-sample `LiquidBurst` majority vote (XKC-Y25-V on soap node, fused via `fuseSoapSensors()`), sleep sensors via `gpio_hold_en`, check `RTC_DATA_ATTR AlarmGate`, connect to 2.4 GHz Wi-Fi, push JSON to `server.py` (`POST /api/push`), optionally send Telegram alert, and sleep (`15 min` paper / `30 min` soap in production, `1 min` during live demo + `0–14 s` random jitter).
- **Why HTTP Push instead of MQTT:** Nodes sleep > 99% of the time and transmit a single one-way telemetry payload per wake. Direct HTTP POST avoids a separate Mosquitto broker, persistent TCP sessions, and keep-alive overhead while keeping active Wi-Fi time brief.

## Pinout (ESP32-S3-DevKitC Defaults)

### ESP32 #1 — Toilet Paper (`SENSOR_MODE = 0`, `config.example.h`)

| VL53L0X Pin | ESP32-S3 Pin | Role |
|---|---|---|
| `VIN` | `3V3` | 3.3 V supply |
| `GND` | `GND` | Common ground |
| `SDA` | `GPIO 8` | I2C data line (`0x29`) |
| `SCL` | `GPIO 9` | I2C clock line |
| `XSHUT` | `GPIO 5` | Hardware sleep power cutoff (`VL53L0X_XSHUT_PIN`) |

### ESP32 #2 — Liquid Soap Dual-Sensor Node (`SENSOR_MODE = 2`, `config.soap.example.h`)

Uses **both** top-mounted `VL53L0X` (continuous fill distance & percentage) **and** externally mounted `XKC-Y25-V` (critical low-level verification and glare/foam override) simultaneously:

| Sensor & Pin | ESP32-S3 Pin | Role |
|---|---|---|
| `VL53L0X VIN` | `3V3` | 3.3 V optical laser supply |
| `VL53L0X GND` | `GND` | Common ground |
| `VL53L0X SDA` | `GPIO 8` | I2C data line (`0x29`) |
| `VL53L0X SCL` | `GPIO 9` | I2C clock line |
| `VL53L0X XSHUT` | `GPIO 5` | Hardware sleep power cutoff (`VL53L0X_XSHUT_PIN`) |
| `XKC-Y25-V VCC` | `5V` | Non-contact capacitive sensor supply |
| `XKC-Y25-V GND` | `GND` | Common ground |
| `XKC-Y25-V OUT` | `GPIO 4` | Digital liquid detection (`LIQUID_SENSOR_PIN`) |

> **Direct 3.3 V Signal:** `XKC-Y25-V` is powered at `5 V` and directly outputs `3.3 V` logic to `GPIO 4` (safe for ESP32-S3 `3.3 V` GPIO pins). For single-sensor fallback testing, set `SENSOR_MODE = 0` (VL53L0X only) or `SENSOR_MODE = 1` (XKC-Y25-V only) in `config.h`.

## Cost Analysis — Bill of Materials (2-Station Prototype)

From Table 3.2 of `IOT_Rapor.docx` (zero monthly cloud costs):

| Component Name | Station Allocation | Qty | Unit Price (TRY) | Total Price (TRY) |
|---|---|---:|---:|---:|
| ESP32-S3-DevKitC | Paper & Liquid Soap | 2 | 640.00 TL | 1,280.00 TL |
| VL53L0X ToF Laser Distance Sensor | Paper & Liquid Soap | 2 | 198.00 TL | 396.00 TL |
| XKC-Y25-V Non-Contact Liquid Level Sensor | Liquid Soap | 1 | 637.00 TL | 637.00 TL |
| Liquid Soap Dispenser | Soap Station | 1 | 147.00 TL | 147.00 TL |
| Paper Towel Dispenser | Paper Station | 1 | 119.00 TL | 119.00 TL |
| **GRAND TOTAL (2 Stations)** | **Complete Prototype** | **7** | — | **2,579.00 TL** |

Each station is powered autonomously by **two 2500 mAh Li-ion batteries**.

## Deep Sleep Battery Life Estimate

Analytical model from `estimateBatteryDays()` in `level.h` using **2 × 2500 mAh Li-ion** batteries per station (`4000 mAh` usable at 80% DoD) and `3.5 s` active wake at `115 mA`:

| Configuration | Wake Period | Avg Current | Estimated Runtime |
|---|---|---:|---:|
| Devkit Paper Node (`1.50 mA` sleep) | Every 15 min | 1.95 mA | ~85 days |
| Devkit Soap Node (`1.50 mA` sleep) | Every 30 min | 1.72 mA | ~96 days |
| Low-Power Custom PCB Paper (`0.16 mA` sleep) | Every 15 min | 0.61 mA | ~274 days |
| Low-Power Custom PCB Soap (`0.15 mA` sleep) | Every 30 min | 0.37 mA | ~446 days |

> **Demo vs. Normal Schedule:** Normal field intervals are `15 min` (paper) and `30 min` (soap). For live classroom demonstrations, `SLEEP_MINUTES = 1` can be configured in `config.h` so nodes push updates once per minute.

## Firmware & Central Server Setup

1. Install **esp32 by Espressif Systems**, **Adafruit VL53L0X**, **UniversalTelegramBot**, and **ArduinoJson** in Arduino IDE.
2. In `SmartCampusLocal/`, copy `config.example.h` (ESP32 #1 Paper) or `config.soap.example.h` (ESP32 #2 Dual-Sensor Soap) to `config.h` (git-ignored). Set `WIFI_SSID`, `WIFI_PASS`, `DASHBOARD_PUSH_URL` (your server PC LAN IP from `ipconfig`), and optionally `USE_STATIC_IP = true` with unique `STATIC_IP`.
3. Start the central fleet server on your PC / Raspberry Pi:

```sh
python server.py --port 8080
```

4. Open `SmartCampusLocal/SmartCampusLocal.ino` in Arduino IDE (it links `dashboard.h` + `dashboard.cpp` in the same sketch folder) and flash each ESP32-S3-DevKitC. Devices automatically appear in the dashboard at `http://localhost:8080` upon waking.

## Offline Demo (No Hardware Needed)

From `SmartCampusIoT/`, run:

```sh
python local_demo.py
```

(Or double-click `BASLAT.bat` on Windows.) Open `http://127.0.0.1:8080` to preview the multi-node auto-discovery dashboard (`node-paper-1` in VL53L0X mode and `node-soap-1` in dual `VL53L0X + XKC-Y25-V` mode) with category filters (`Tümü`, `Sabunluklar`, `Tuvalet Kağıtları`, `Kritik / Boş`).

Interactive demo commands include `d 100`, `p 25`, `soap liquid off`, `soap liquid on`, `soap d 120`, `error`, `offline`, `online`, `5`.

## Industrial Scaling Roadmap

1. **Custom SMD PCB + IP65/IP67 Enclosure:** Replace DevKit + jumper wires with a compact conformal-coated SMD PCB inside a humidity- and chemical-resistant sealed enclosure.
2. **Ultra-Low Power (`Li-SOCl2`):** Pair ultra-low quiescent regulators with `Li-SOCl2` cells for `1–2 year` maintenance-free operation.
3. **Industrial Communication:** Scale to multi-story buildings via `LoRaWAN`, `Zigbee`, or `ESP-NOW` gateways forwarding `MQTT over TLS`.
4. **OTA & Enterprise BMS:** Add secure Over-The-Air firmware updates, REST API integration into Building Management Systems (BMS), and predictive depletion routing.

## Update the UI

Edit `dashboard.html`, then run:

```sh
python tools/embed_dashboard.py
```

This updates `SmartCampusLocal/dashboard.h` (`extern` declaration) and `SmartCampusLocal/dashboard.cpp` (embedded HTML).

## Tests

From `SmartCampusIoT/`:

```sh
python -m unittest discover -s tests -p "test_*.py" -v
cl /nologo /EHsc /std:c++17 /W4 /Fe:test_level.exe tests\test_level.cpp && test_level.exe
```

See `docs/TEST-CHECKLIST.md` for hardware validation checks. Never commit `SmartCampusLocal/config.h` or `campus_state.json`.
