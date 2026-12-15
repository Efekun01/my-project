#pragma once
#include <stdint.h>

// Pure logic layer; compiled both by ESP32 firmware and host-side unit tests.
enum TowelStatus { STATUS_UNKNOWN, STATUS_FULL, STATUS_MEDIUM, STATUS_EMPTY };
enum SensorMode { SENSOR_VL53L0X = 0, SENSOR_LIQUID_NONCONTACT = 1, SENSOR_DUAL = 2 };

inline const char* statusText(TowelStatus s) {
  switch (s) {
    case STATUS_FULL:   return "FULL";
    case STATUS_MEDIUM: return "MEDIUM";
    case STATUS_EMPTY:  return "EMPTY";
    default:            return "MEASURING";
  }
}

inline const char* sensorTypeText(SensorMode m) {
  if (m == SENSOR_DUAL) return "dual_vl53l0x_xkc";
  return (m == SENSOR_LIQUID_NONCONTACT) ? "liquid_noncontact" : "vl53l0x";
}

inline TowelStatus classifyDistance(int d, int full, int empty) {
  if (d < 0) return STATUS_UNKNOWN;
  if (d <= full) return STATUS_FULL;
  if (d >= empty) return STATUS_EMPTY;
  return STATUS_MEDIUM;
}

inline int levelPercent(int d, int full, int empty) {
  if (d < 0 || empty <= full) return -1;
  if (d <= full) return 100;
  if (d >= empty) return 0;
  // Round half up, with endpoint clamping above.
  return ((empty - d) * 100 + (empty - full) / 2) / (empty - full);
}

inline TowelStatus classifyLiquid(bool liquidDetected) {
  return liquidDetected ? STATUS_FULL : STATUS_EMPTY;
}

inline int liquidLevelPercent(bool liquidDetected) {
  return liquidDetected ? 100 : 0;
}

struct DualReading {
  bool valid = false;
  TowelStatus status = STATUS_UNKNOWN;
  int percent = -1;
  bool liquidOverride = false;
};

// Fuse top-mounted VL53L0X ranging with external XKC-Y25-V low-level verification.
inline DualReading fuseSoapSensors(
    bool vlValid,
    int distanceMm,
    int fullMm,
    int emptyMm,
    bool liquidValid,
    bool liquidDetected) {
  DualReading out;
  if (vlValid && liquidValid) {
    out.valid = true;
    if (!liquidDetected) {
      // Capacitive low-level check confirms reservoir is empty even if optical laser reflects off foam/wall.
      out.status = STATUS_EMPTY;
      out.percent = 0;
      out.liquidOverride = (classifyDistance(distanceMm, fullMm, emptyMm) != STATUS_EMPTY);
      return out;
    }
    TowelStatus vlStatus = classifyDistance(distanceMm, fullMm, emptyMm);
    int vlPct = levelPercent(distanceMm, fullMm, emptyMm);
    if (vlStatus == STATUS_EMPTY || vlPct < 10) {
      // Capacitive sensor confirms liquid is still present; prevent false EMPTY from clear-soap pass-through.
      out.status = STATUS_MEDIUM;
      out.percent = 10;
      out.liquidOverride = true;
      return out;
    }
    out.status = vlStatus;
    out.percent = vlPct;
    return out;
  }
  if (vlValid) {
    out.valid = true;
    out.status = classifyDistance(distanceMm, fullMm, emptyMm);
    out.percent = levelPercent(distanceMm, fullMm, emptyMm);
    return out;
  }
  if (liquidValid) {
    out.valid = true;
    out.status = classifyLiquid(liquidDetected);
    out.percent = liquidLevelPercent(liquidDetected);
    return out;
  }
  return out;
}

// Telegram notification gate: preserves last confirmed state across invalid readings.
// Use requiredSamples = 1 in Deep Sleep mode, or default 2 in continuous polling.
struct AlarmGate {
  int confirmed = -1, candidate = -1, count = 0;

  int update(TowelStatus s, int requiredSamples = 2) {
    if (requiredSamples < 1) requiredSamples = 1;
    if (s == STATUS_UNKNOWN) { candidate = -1; count = 0; return 0; }
    int next = (s == STATUS_EMPTY) ? 1 : 0;
    if (next == confirmed) { candidate = -1; count = 0; return 0; }
    if (next != candidate) { candidate = next; count = 1; }
    else { ++count; }

    if (count < requiredSamples) return 0;
    int previous = confirmed;
    confirmed = next;
    candidate = -1;
    count = 0;
    return (next == 1) ? 1 : (previous == 1 ? 2 : 0);
  }
};

// 5-sample median collector that discards I2C errors and out-of-range measurements.
struct SensorBurst {
  static constexpr int CAPACITY = 5;
  static constexpr int MAX_VALID_MM = 2000;

  int samples[CAPACITY] = {};
  int validCount = 0;
  int sampleCount = 0;
  int i2cErrors = 0;

  void reset() {
    validCount = 0;
    sampleCount = 0;
    i2cErrors = 0;
  }

  void record(bool i2cError, int distanceMm) {
    if (sampleCount >= CAPACITY) return;
    ++sampleCount;
    if (i2cError) {
      ++i2cErrors;
      return;
    }
    if (distanceMm > 0 && distanceMm < MAX_VALID_MM) {
      samples[validCount++] = distanceMm;
    }
  }

  bool ready() const {
    return sampleCount >= CAPACITY;
  }

  bool allI2cFailed() const {
    return sampleCount > 0 && i2cErrors == sampleCount;
  }

  int median() const {
    if (validCount == 0) return -1;
    int sorted[CAPACITY] = {};
    for (int i = 0; i < validCount; ++i) {
      sorted[i] = samples[i];
    }
    for (int i = 0; i < validCount - 1; ++i) {
      for (int j = 0; j < validCount - i - 1; ++j) {
        if (sorted[j] > sorted[j + 1]) {
          int tmp = sorted[j];
          sorted[j] = sorted[j + 1];
          sorted[j + 1] = tmp;
        }
      }
    }
    return sorted[validCount / 2];
  }
};

// 5-sample majority vote collector for digital non-contact liquid sensor (XKC-Y25).
struct LiquidBurst {
  static constexpr int CAPACITY = 5;

  int detectedCount = 0;
  int sampleCount = 0;

  void reset() {
    detectedCount = 0;
    sampleCount = 0;
  }

  void record(bool detected) {
    if (sampleCount >= CAPACITY) return;
    ++sampleCount;
    if (detected) {
      ++detectedCount;
    }
  }

  bool ready() const {
    return sampleCount >= CAPACITY;
  }

  bool liquidDetected() const {
    return sampleCount > 0 && detectedCount * 2 >= sampleCount;
  }
};

// Estimate Deep Sleep battery runtime in days from cell capacity and wake profile.
inline double estimateBatteryDays(
    double usableMah,
    double sleepMa,
    double activeMa,
    double activeSec,
    uint32_t sleepMin) {
  if (usableMah <= 0.0 || sleepMa < 0.0 || activeMa < 0.0 || activeSec < 0.0 || sleepMin == 0) {
    return 0.0;
  }
  double wakesPerHour = 60.0 / static_cast<double>(sleepMin);
  double activeMahPerWake = activeMa * (activeSec / 3600.0);
  double avgMa = sleepMa + wakesPerHour * activeMahPerWake;
  if (avgMa <= 0.0) return 0.0;
  return (usableMah / avgMa) / 24.0;
}
