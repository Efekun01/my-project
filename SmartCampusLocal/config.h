#pragma once
// ESP32 #1: Toilet Paper Station (Never commit config.h)
constexpr char WIFI_SSID[] = "Efenin";
constexpr char WIFI_PASS[] = "untp1737";

constexpr char AP_SSID[]   = "SmartCampus-Paper";
constexpr char AP_PASS[]   = "CHANGE_ME"; // Keep CHANGE_ME to disable fallback AP, or set 8+ char password

constexpr char MDNS_HOST[] = "node-paper";
constexpr char ITEM_NAME[] = "TUVALET KAĞIDI";
constexpr char LOCATION[]  = "Mühendislik Fakültesi / Tuvalet Kağıdı";

constexpr char BOT_TOKEN[] = ""; // empty = Telegram disabled
constexpr char CHAT_ID[]   = "";

constexpr int I2C_SDA_PIN        = 8;
constexpr int I2C_SCL_PIN        = 9;
constexpr int THRESHOLD_FULL_MM  = 70;   // Measure actual full roll distance (mm)
constexpr int THRESHOLD_EMPTY_MM = 130;  // Measure actual empty tube/wall distance (mm)

// Set true only after checking your router's subnet with `ipconfig`
constexpr bool USE_STATIC_IP     = false;
constexpr uint8_t STATIC_IP[4]   = {192, 168, 1, 51};
constexpr uint8_t GATEWAY_IP[4]  = {192, 168, 1, 1};
constexpr uint8_t SUBNET_MASK[4] = {255, 255, 255, 0};
constexpr uint8_t DNS_IP[4]      = {8, 8, 8, 8};