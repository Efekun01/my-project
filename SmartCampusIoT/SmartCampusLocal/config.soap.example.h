#pragma once
#include <stdint.h>

// ESP32 #2: Liquid Soap Station (Copy to config.h before flashing. Never commit config.h.)
// Dual-sensor architecture by default (SENSOR_MODE = 2):
//   1. Top-mounted VL53L0X ToF laser measures continuous fill distance & percentage (I2C + XSHUT).
//   2. Side-mounted XKC-Y25-V non-contact capacitive sensor verifies critical low-level liquid presence.

// --- WI-FI SETTINGS ---
constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
constexpr char WIFI_PASS[] = "YOUR_WIFI_PASSWORD";

constexpr char AP_SSID[]   = "SmartCampus-Soap";
constexpr char AP_PASS[]   = "CHANGE_ME"; // Keep CHANGE_ME to disable fallback AP

// --- DEVICE & LOCATION IDENTITY ---
constexpr char DEVICE_ID[]     = "node-soap-1"; // Unique ID per node
constexpr char ITEM_CATEGORY[] = "soap";        // "paper" or "soap"
constexpr char MDNS_HOST[]     = "node-soap-1";
constexpr char ITEM_NAME[]     = "SIVI SABUNLUK";
constexpr char LOCATION[]      = "Mühendislik Fakültesi / Sıvı Sabunluk";

// --- TELEGRAM SETTINGS ---
constexpr char BOT_TOKEN[] = ""; // Empty = Telegram disabled
constexpr char CHAT_ID[]   = "";

// --- HARDWARE & CALIBRATION ---
// Verify GPIO pins for your exact ESP32 board (defaults target ESP32-S3).
constexpr int SENSOR_MODE                = 2;     // 0 = VL53L0X only, 1 = XKC-Y25 only, 2 = Dual (VL53L0X + XKC-Y25)
constexpr int I2C_SDA_PIN                = 8;     // VL53L0X I2C SDA (active in dual & VL53L0X modes)
constexpr int I2C_SCL_PIN                = 9;     // VL53L0X I2C SCL (active in dual & VL53L0X modes)
constexpr int VL53L0X_XSHUT_PIN          = 5;     // Cuts VL53L0X standby draw during Deep Sleep (-1 = disabled)
constexpr int THRESHOLD_FULL_MM          = 70;    // Full soap level distance (mm, active in dual & VL53L0X modes)
constexpr int THRESHOLD_EMPTY_MM         = 130;   // Empty soap level distance (mm, active in dual & VL53L0X modes)
// XKC-Y25-V VCC -> 5V, GND -> GND, OUT -> GPIO 4 (outputs 3.3V logic directly).
constexpr int LIQUID_SENSOR_PIN          = 4;
constexpr int LIQUID_POWER_PIN           = -1;    // Optional GPIO/MOSFET power gate for Deep Sleep (-1 = wired directly to 5V rail)
constexpr bool LIQUID_USE_INTERNAL_PULLUP = false; // false = XKC-Y25-V push-pull, true = NPN open-collector variant
constexpr bool LIQUID_DETECTED_HIGH      = true;  // true = HIGH means liquid present, false = inverted/NPN

// --- DEEP SLEEP & TIMING ---
constexpr uint32_t SLEEP_MINUTES       = 30; // Soap wake period (30 min normal; set to 1 for live presentation demo)
constexpr int ALARM_CONFIRM_SAMPLES    = 1;  // Single-wake confirmation in Deep Sleep
constexpr uint32_t LOCAL_WEB_WINDOW_MS = 0;  // 0 = off for maximum battery life

// --- CENTRAL SERVER (server.py) PUSH URL ---
// Replace with your PC's LAN IP found via `ipconfig` on Windows:
constexpr char DASHBOARD_PUSH_URL[] = "http://192.168.1.50:8080/api/push";

// --- STATIC IP (Set true on real LAN for fast ~1.5 s Deep Sleep Wi-Fi connect) ---
constexpr bool USE_STATIC_IP     = false;
constexpr uint8_t STATIC_IP[4]   = {192, 168, 1, 202};
constexpr uint8_t GATEWAY_IP[4]  = {192, 168, 1, 1};
constexpr uint8_t SUBNET_MASK[4] = {255, 255, 255, 0};
constexpr uint8_t DNS_IP[4]      = {8, 8, 8, 8};
