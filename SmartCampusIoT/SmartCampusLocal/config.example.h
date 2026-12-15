#pragma once
#include <stdint.h>

// ESP32 #1: Toilet Paper Station (Copy to config.h before flashing. Never commit config.h.)

// --- WI-FI SETTINGS ---
constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
constexpr char WIFI_PASS[] = "YOUR_WIFI_PASSWORD";

constexpr char AP_SSID[]   = "SmartCampus-Paper";
constexpr char AP_PASS[]   = "CHANGE_ME"; // Keep CHANGE_ME to disable fallback AP

// --- DEVICE & LOCATION IDENTITY ---
constexpr char DEVICE_ID[]     = "node-paper-1"; // Unique ID per node
constexpr char ITEM_CATEGORY[] = "paper";        // "paper" or "soap"
constexpr char MDNS_HOST[]     = "node-paper-1";
constexpr char ITEM_NAME[]     = "TUVALET KAĞIDI";
constexpr char LOCATION[]      = "Mühendislik Fakültesi / Tuvalet Kağıdı";

// --- TELEGRAM SETTINGS ---
constexpr char BOT_TOKEN[] = ""; // Empty = Telegram disabled
constexpr char CHAT_ID[]   = "";

// --- HARDWARE & CALIBRATION ---
// Verify I2C/XSHUT pins for your exact ESP32 board (defaults target ESP32-S3).
constexpr int SENSOR_MODE                = 0;     // 0 = VL53L0X laser distance, 1 = XKC-Y25 only, 2 = Dual (VL53L0X + XKC-Y25)
constexpr int I2C_SDA_PIN                = 8;
constexpr int I2C_SCL_PIN                = 9;
constexpr int VL53L0X_XSHUT_PIN          = 5;     // Cuts sensor standby draw during Deep Sleep (-1 = disabled)
constexpr int THRESHOLD_FULL_MM          = 70;    // Full paper roll distance (mm)
constexpr int THRESHOLD_EMPTY_MM         = 130;   // Empty roll/backplate distance (mm)
constexpr int LIQUID_SENSOR_PIN          = -1;    // Unused in VL53L0X mode
constexpr int LIQUID_POWER_PIN           = -1;    // Unused in VL53L0X mode
constexpr bool LIQUID_USE_INTERNAL_PULLUP = false;
constexpr bool LIQUID_DETECTED_HIGH      = true;

// --- DEEP SLEEP & TIMING ---
constexpr uint32_t SLEEP_MINUTES       = 15; // Paper wake period (15 min)
constexpr int ALARM_CONFIRM_SAMPLES    = 1;  // Single-wake confirmation in Deep Sleep
constexpr uint32_t LOCAL_WEB_WINDOW_MS = 0;  // 0 = off for maximum battery life

// --- CENTRAL SERVER (server.py) PUSH URL ---
// Replace with your PC's LAN IP found via `ipconfig` on Windows:
constexpr char DASHBOARD_PUSH_URL[] = "http://192.168.1.50:8080/api/push";

// --- STATIC IP (Set true on real LAN for fast ~1.5 s Deep Sleep Wi-Fi connect) ---
constexpr bool USE_STATIC_IP     = false;
constexpr uint8_t STATIC_IP[4]   = {192, 168, 1, 201};
constexpr uint8_t GATEWAY_IP[4]  = {192, 168, 1, 1};
constexpr uint8_t SUBNET_MASK[4] = {255, 255, 255, 0};
constexpr uint8_t DNS_IP[4]      = {8, 8, 8, 8};
