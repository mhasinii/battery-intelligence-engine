#ifndef CONFIG_H
#define CONFIG_H


namespace BatteryConfig {

    // ---- Pack topology -----------------------------------------------------
    constexpr int NUM_CELLS = 4;

    // ---- ADC characteristics ------------------------------------------------
    // 12-bit ADC is typical of ESP32 / STM32 / many AVR alternatives.
    constexpr int   ADC_RESOLUTION_BITS = 12;
    constexpr int   ADC_MAX_VALUE       = (1 << ADC_RESOLUTION_BITS) - 1; // 4095
    constexpr float ADC_REF_VOLTAGE     = 3.3f; // volts, ADC full-scale reference

    // ---- Voltage divider ratios ---------------------------------------------
    // Each cell tap sits at a higher potential than the ADC can tolerate, so a
    // resistor divider scales it down before it reaches the pin. Ratio = Vcell
    // / Vpin. Adjust per channel if your hardware uses different resistor pairs.
    constexpr float VOLTAGE_DIVIDER_RATIO[NUM_CELLS] = {2.0f, 2.0f, 2.0f, 2.0f};

    // ---- Cell electrical limits (typical 18650 Li-ion / Li-Po) ---------------
    constexpr float CELL_NOMINAL_V        = 3.70f; // nominal resting voltage
    constexpr float CELL_FULL_CHARGE_V    = 4.20f; // top of normal operating window
    constexpr float CELL_SAFE_LOW_V       = 3.00f; // bottom of normal operating window
    constexpr float CELL_OVER_DISCHARGE_V = 2.50f; // below this = irreversible damage risk
    constexpr float CELL_OVER_CHARGE_V    = 4.35f; // above this = thermal runaway risk

    // ---- Imbalance thresholds (percentage of pack average voltage) ----------
    // imbalance% = (Vmax - Vmin) / Vavg * 100
    constexpr float IMBALANCE_HEALTHY_MAX = 1.5f; // <= this -> Healthy
    constexpr float IMBALANCE_MINOR_MAX   = 5.0f; // <= this -> Minor Imbalance
                                                    // >  this -> Critical Imbalance

    // ---- Sampling ------------------------------------------------------------
    constexpr int           SAMPLES_PER_READING = 8;    // oversampling factor for noise reduction
    constexpr unsigned long SAMPLE_INTERVAL_MS  = 1000; // real-deployment sample period

} // namespace BatteryConfig

#endif // CONFIG_H
