#include <Arduino.h>

// ================= CONFIG =================
namespace Config {
  constexpr int   NUM_CELLS               = 4;

  constexpr float CELL_NOMINAL_V          = 3.70f;
  constexpr float CELL_FULL_CHARGE_V      = 4.20f;
  constexpr float CELL_SAFE_LOW_V         = 3.00f;
  constexpr float CELL_OVER_DISCHARGE_V   = 2.50f;
  constexpr float CELL_OVER_CHARGE_V      = 4.35f;

  constexpr float IMBALANCE_HEALTHY_MAX   = 1.5f;
  constexpr float IMBALANCE_MINOR_MAX     = 5.0f;

  constexpr float ADC_REF_VOLTAGE         = 5.0f;
  constexpr int   ADC_MAX_CODE            = 1023;
  constexpr int   SAMPLES_PER_READING     = 8;

  constexpr float SIM_CELL_MIN_V          = 2.0f;
  constexpr float SIM_CELL_MAX_V          = 4.5f;

  constexpr int CELL_PINS[NUM_CELLS] = {A0, A1, A2, A3};

  constexpr unsigned long SAMPLE_PERIOD_MS = 500;
}

// ================= ANALOG INPUT HAL =================
class AnalogInputHAL {
public:
  static void begin() {
  }

  static float readCellVoltage(int channel) {
    long sum = 0;
    for (int i = 0; i < Config::SAMPLES_PER_READING; i++) {
      sum += analogRead(Config::CELL_PINS[channel]);
    }
    float avgCode = (float)sum / Config::SAMPLES_PER_READING;
    float pinVoltage = (avgCode / (float)Config::ADC_MAX_CODE) * Config::ADC_REF_VOLTAGE;
    float fraction = pinVoltage / Config::ADC_REF_VOLTAGE;
    return Config::SIM_CELL_MIN_V + fraction * (Config::SIM_CELL_MAX_V - Config::SIM_CELL_MIN_V);
  }
};

// ================= BATTERY CELL =================
class BatteryCell {
public:
  void update(float voltage) { _voltage = voltage; }
  float voltage() const { return _voltage; }

  bool isOverDischarged() const { return _voltage < Config::CELL_OVER_DISCHARGE_V; }
  bool isOverCharged()    const { return _voltage > Config::CELL_OVER_CHARGE_V; }
  bool isBelowSafeLow()   const { return _voltage < Config::CELL_SAFE_LOW_V; }
  bool isAboveFullCharge() const { return _voltage > Config::CELL_FULL_CHARGE_V; }

  bool isOutsideNormalWindow() const {
    return isBelowSafeLow() || isAboveFullCharge();
  }
  bool isOutsideAbsoluteLimits() const {
    return isOverDischarged() || isOverCharged();
  }

private:
  float _voltage = Config::CELL_NOMINAL_V;
};

// ================= BATTERY PACK =================
struct PackStats {
  float total       = 0.0f;
  float average     = 0.0f;
  float minVoltage  = 0.0f;
  float maxVoltage  = 0.0f;
  int   weakestCell   = 0;
  int   strongestCell = 0;
  float imbalancePct  = 0.0f;
};

class BatteryPack {
public:
  void updateCellVoltage(int cellIndex, float voltage) {
    _cells[cellIndex].update(voltage);
  }

  const BatteryCell& cell(int cellIndex) const { return _cells[cellIndex]; }

  PackStats computeStats() const {
    PackStats stats;
    stats.minVoltage = _cells[0].voltage();
    stats.maxVoltage = _cells[0].voltage();
    stats.weakestCell = 0;
    stats.strongestCell = 0;

    for (int i = 0; i < Config::NUM_CELLS; i++) {
      float v = _cells[i].voltage();
      stats.total += v;

      if (v < stats.minVoltage) {
        stats.minVoltage = v;
        stats.weakestCell = i;
      }
      if (v > stats.maxVoltage) {
        stats.maxVoltage = v;
        stats.strongestCell = i;
      }
    }

    stats.average = stats.total / Config::NUM_CELLS;

    if (stats.average > 0.0f) {
      stats.imbalancePct = ((stats.maxVoltage - stats.minVoltage) / stats.average) * 100.0f;
    } else {
      stats.imbalancePct = 0.0f;
    }

    return stats;
  }

private:
  BatteryCell _cells[Config::NUM_CELLS];
};

// ================= HEALTH CLASSIFIER =================
enum class HealthState {
  HEALTHY,
  MINOR_IMBALANCE,
  CRITICAL_IMBALANCE,
  PACK_FAILURE
};

const char* toString(HealthState state) {
  switch (state) {
    case HealthState::HEALTHY:            return "HEALTHY";
    case HealthState::MINOR_IMBALANCE:    return "MINOR_IMBALANCE";
    case HealthState::CRITICAL_IMBALANCE: return "CRITICAL_IMBALANCE";
    case HealthState::PACK_FAILURE:       return "PACK_FAILURE";
  }
  return "UNKNOWN";
}

class HealthClassifier {
public:
  static HealthState classify(const BatteryPack& pack, const PackStats& stats) {
    for (int i = 0; i < Config::NUM_CELLS; i++) {
      if (pack.cell(i).isOutsideAbsoluteLimits()) {
        return HealthState::PACK_FAILURE;
      }
    }

    if (stats.imbalancePct > Config::IMBALANCE_MINOR_MAX) {
      return HealthState::CRITICAL_IMBALANCE;
    }
    for (int i = 0; i < Config::NUM_CELLS; i++) {
      if (pack.cell(i).isOutsideNormalWindow()) {
        return HealthState::CRITICAL_IMBALANCE;
      }
    }

    if (stats.imbalancePct > Config::IMBALANCE_HEALTHY_MAX) {
      return HealthState::MINOR_IMBALANCE;
    }

    return HealthState::HEALTHY;
  }
};

// ================= MAIN PROGRAM =================
BatteryPack pack;
HealthState lastState = HealthState::HEALTHY;
unsigned long lastSampleMs = 0;
unsigned long tick = 0;

void printReport(const PackStats& stats, HealthState state) {
  Serial.println(F("----------------------------------------"));
  Serial.print(F("Tick: "));
  Serial.println(tick);

  for (int i = 0; i < Config::NUM_CELLS; i++) {
    Serial.print(F("  Cell "));
    Serial.print(i + 1);
    Serial.print(F(": "));
    Serial.print(pack.cell(i).voltage(), 3);
    Serial.println(F(" V"));
  }

  Serial.print(F("  Pack avg : "));
  Serial.print(stats.average, 3);
  Serial.println(F(" V"));

  Serial.print(F("  Pack tot : "));
  Serial.print(stats.total, 3);
  Serial.println(F(" V"));

  Serial.print(F("  Imbalance: "));
  Serial.print(stats.imbalancePct, 2);
  Serial.println(F(" %"));

  Serial.print(F("  Weakest  : Cell "));
  Serial.println(stats.weakestCell + 1);

  Serial.print(F("  Strongest: Cell "));
  Serial.println(stats.strongestCell + 1);

  Serial.print(F("  STATE    : "));
  Serial.println(toString(state));

  if (state != lastState) {
    Serial.print(F("  >>> STATE CHANGE: "));
    Serial.print(toString(lastState));
    Serial.print(F(" -> "));
    Serial.println(toString(state));
    lastState = state;
  }
}

void setup() {
  Serial.begin(115200);
  AnalogInputHAL::begin();
  Serial.println(F("Adaptive Multi-Cell Battery Intelligence Engine (Wokwi)"));
  Serial.println(F("Turn the potentiometers to change each cell's voltage."));
}

void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs < Config::SAMPLE_PERIOD_MS) {
    return;
  }
  lastSampleMs = now;
  tick++;

  for (int i = 0; i < Config::NUM_CELLS; i++) {
    float v = AnalogInputHAL::readCellVoltage(i);
    pack.updateCellVoltage(i, v);
  }

  PackStats stats = pack.computeStats();
  HealthState state = HealthClassifier::classify(pack, stats);

  printReport(stats, state);
}
