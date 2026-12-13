#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <UniversalTelegramBot.h>
#include <Adafruit_VL53L0X.h>
#include <time.h>
#include <cstring>
#include "driver/gpio.h"

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif
#include "level.h"
#include "dashboard.h"

static_assert(THRESHOLD_EMPTY_MM > THRESHOLD_FULL_MM, "Invalid calibration");

#define uS_TO_S_FACTOR 1000000ULL

Adafruit_VL53L0X lox;
WebServer server(80);

// Preserved across Deep Sleep in ESP32 RTC memory.
RTC_DATA_ATTR AlarmGate rtcAlarmGate;
RTC_DATA_ATTR uint32_t rtcSequence = 0;

TowelStatus currentStatus = STATUS_UNKNOWN;
int currentDistanceMm = -1;
const bool telegramEnabled = BOT_TOKEN[0] != '\0' && CHAT_ID[0] != '\0';

String jsonString(const String& v) {
  String out = "\"";
  for (unsigned int i = 0; i < v.length(); ++i) {
    char c = v[i];
    if (c == '\"' || c == '\\') { out += '\\'; out += c; }
    else if ((unsigned char)c < 32) {
      char buf[7];
      snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
      out += buf;
    } else out += c;
  }
  out += '\"';
  return out;
}

void wakeSensorHardware() {
  if (VL53L0X_XSHUT_PIN >= 0) {
    gpio_hold_dis((gpio_num_t)VL53L0X_XSHUT_PIN);
    pinMode(VL53L0X_XSHUT_PIN, OUTPUT);
    digitalWrite(VL53L0X_XSHUT_PIN, HIGH);
    delay(15);
  }
}

void sleepSensorHardware() {
  if (VL53L0X_XSHUT_PIN >= 0) {
    digitalWrite(VL53L0X_XSHUT_PIN, LOW);
    gpio_hold_en((gpio_num_t)VL53L0X_XSHUT_PIN);
  }
}

int readDistanceBurst() {
  SensorBurst burst;
  for (int i = 0; i < SensorBurst::CAPACITY; ++i) {
    VL53L0X_RangingMeasurementData_t measure = {};
    auto err = lox.rangingTest(&measure, false);
    bool i2cErr = (err != 0);
    int dist = (!i2cErr && measure.RangeStatus != 4) ? (int)measure.RangeMilliMeter : -1;
    burst.record(i2cErr, dist);
    delay(15);
  }
  return burst.median();
}

String buildReadingJson(const char* tgState) {
  bool connected = (WiFi.status() == WL_CONNECTED);
  bool valid = (currentDistanceMm >= 0);
  int pct = valid ? levelPercent(currentDistanceMm, THRESHOLD_FULL_MM, THRESHOLD_EMPTY_MM) : -1;

  String json = "{";
  json += "\"device_id\":" + jsonString(DEVICE_ID);
  json += ",\"category\":" + jsonString(ITEM_CATEGORY);
  json += ",\"device\":" + jsonString(MDNS_HOST);
  json += ",\"item\":" + jsonString(ITEM_NAME);
  json += ",\"location\":" + jsonString(LOCATION);
  json += ",\"distance_mm\":" + String(currentDistanceMm);
  json += ",\"status\":" + jsonString(statusText(currentStatus));
  json += ",\"is_empty\":" + String(currentStatus == STATUS_EMPTY ? "true" : "false");
  json += ",\"rssi\":" + (connected ? String(WiFi.RSSI()) : String("null"));
  json += ",\"level_percent\":" + (valid ? String(pct) : String("null"));
  json += ",\"sensor_valid\":" + String(valid ? "true" : "false");
  json += ",\"full_mm\":" + String(THRESHOLD_FULL_MM);
  json += ",\"empty_mm\":" + String(THRESHOLD_EMPTY_MM);
  json += ",\"wifi_connected\":" + String(connected ? "true" : "false");
  json += ",\"ip\":" + jsonString(connected ? WiFi.localIP().toString() : String("0.0.0.0"));
  json += ",\"telegram_state\":" + jsonString(tgState);
  json += ",\"sequence\":" + String(rtcSequence);
  json += ",\"sleep_minutes\":" + String(SLEEP_MINUTES);
  json += "}";
  return json;
}

bool connectWifiFast() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(MDNS_HOST);

  if (USE_STATIC_IP) {
    WiFi.config(
      IPAddress(STATIC_IP[0], STATIC_IP[1], STATIC_IP[2], STATIC_IP[3]),
      IPAddress(GATEWAY_IP[0], GATEWAY_IP[1], GATEWAY_IP[2], GATEWAY_IP[3]),
      IPAddress(SUBNET_MASK[0], SUBNET_MASK[1], SUBNET_MASK[2], SUBNET_MASK[3]),
      IPAddress(DNS_IP[0], DNS_IP[1], DNS_IP[2], DNS_IP[3])
    );
  }

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 5000) {
    delay(25);
  }
  return (WiFi.status() == WL_CONNECTED);
}

void pushToExternalDashboard(const String& payload) {
  if (strlen(DASHBOARD_PUSH_URL) == 0) return;

  HTTPClient http;
  http.setTimeout(3000);
  if (http.begin(DASHBOARD_PUSH_URL)) {
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(payload);
    Serial.printf("[Dashboard] HTTP %d\n", code);
    http.end();
  }
}

bool sendTelegramSync(int noticeType, int distanceMm, int percent) {
  if (!telegramEnabled || noticeType == 0) return false;

  if (time(nullptr) < 1700000000) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    uint32_t ntpStart = millis();
    while (time(nullptr) < 1700000000 && (millis() - ntpStart) < 3000) {
      delay(50);
    }
  }

  WiFiClientSecure client;
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  client.setHandshakeTimeout(8);
  UniversalTelegramBot bot(BOT_TOKEN, client);

  String msg = (noticeType == 1)
    ? String("⚠️ ") + ITEM_NAME + " BİTTİ"
    : String("✅ ") + ITEM_NAME + " SEVİYESİ YENİDEN YETERLİ";
  msg += "\n"; msg += LOCATION;
  msg += "\nCihaz: "; msg += DEVICE_ID;
  msg += "\nÖlçüm: "; msg += String(distanceMm); msg += " mm (%"; msg += String(percent); msg += ")";

  bool ok = bot.sendMessage(CHAT_ID, msg, "");
  client.stop();
  Serial.println(ok ? "[Telegram] Gönderildi" : "[Telegram] Gönderilemedi");
  return ok;
}

void goToDeepSleep() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  // Random 0-14 s jitter prevents multi-node Wi-Fi contention on wake.
  uint64_t jitterSec = esp_random() % 15;
  uint64_t totalSleepSec = ((uint64_t)SLEEP_MINUTES * 60ULL) + jitterSec;

  Serial.printf("[Sleep] %lu dk + %llu sn derin uykuya geçiliyor...\n",
                (unsigned long)SLEEP_MINUTES, jitterSec);
  Serial.flush();

  esp_sleep_enable_timer_wakeup(totalSleepSec * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  delay(100);
  ++rtcSequence;
  Serial.printf("\n=== %s (%s) | Döngü #%lu ===\n",
                ITEM_NAME, DEVICE_ID, (unsigned long)rtcSequence);

  // Step 1: Wake VL53L0X while Wi-Fi is off, take 5-sample median, cut sensor power via XSHUT.
  wakeSensorHardware();
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  if (lox.begin()) {
    currentDistanceMm = readDistanceBurst();
  } else {
    currentDistanceMm = -1;
    Serial.println("[Sensor] VL53L0X algılanamadı");
  }
  sleepSensorHardware();

  currentStatus = classifyDistance(currentDistanceMm, THRESHOLD_FULL_MM, THRESHOLD_EMPTY_MM);
  int pct = (currentDistanceMm >= 0)
    ? levelPercent(currentDistanceMm, THRESHOLD_FULL_MM, THRESHOLD_EMPTY_MM)
    : -1;

  Serial.printf("[Sensor] %s | %d mm (%%%d)\n", statusText(currentStatus), currentDistanceMm, pct);

  int noticeType = rtcAlarmGate.update(currentStatus, ALARM_CONFIRM_SAMPLES);

  // Step 2: Fast static-IP Wi-Fi connect + optional Telegram alert.
  if (connectWifiFast()) {
    Serial.printf("[WiFi] Bağlandı IP: %s\n", WiFi.localIP().toString().c_str());

    const char* tgState = telegramEnabled ? (noticeType ? "SENDING" : "IDLE") : "DISABLED";
    if (noticeType != 0 && telegramEnabled) {
      bool sent = sendTelegramSync(noticeType, currentDistanceMm, pct);
      tgState = sent ? "OK" : "ERROR";
    }

    // Step 3: Push telemetry to central server.py fleet dashboard.
    String jsonPayload = buildReadingJson(tgState);
    pushToExternalDashboard(jsonPayload);

    // Optional local HTTP window if configured (> 0 ms).
    if (LOCAL_WEB_WINDOW_MS > 0) {
      MDNS.begin(MDNS_HOST);
      server.on("/", HTTP_GET, []() {
        server.sendHeader("Cache-Control", "no-store");
        server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML);
      });
      server.on("/api/state", HTTP_GET, [&jsonPayload]() {
        String stateWrap = "{\"devices\":{\"" + String(DEVICE_ID) + "\":" + jsonPayload + "}}";
        server.sendHeader("Cache-Control", "no-store");
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.send(200, "application/json; charset=utf-8", stateWrap);
      });
      server.begin();
      uint32_t winStart = millis();
      while (millis() - winStart < LOCAL_WEB_WINDOW_MS) {
        server.handleClient();
        delay(2);
      }
    }
  } else {
    Serial.println("[WiFi] Bağlantı zaman aşımına uğradı");
  }

  // Step 4: Enter Deep Sleep.
  goToDeepSleep();
}

void loop() {}
