#ifndef ANALOG_INPUT_HAL_H
#define ANALOG_INPUT_HAL_H

#include <array>
#include "Config.h"

class AnalogInputHAL {
public:
    AnalogInputHAL();

    // Oversampled raw ADC code (0..ADC_MAX_VALUE) for the given channel.
    int readRaw(int channel) const;

    // Actual cell terminal voltage, after reversing the voltage-divider scaling.
    float readCellVoltage(int channel) const;

    // Advances the internal simulation clock by one sample period. In a real
    // deployment this is a no-op (time advances on its own); here it applies
    // configured drift rates so scenarios evolve over time.
    void advanceSimulationTick();

    // --- Simulation/demo hooks ------------------------------------------
    // Set the current simulated resting voltage for a channel.
    void setSimulatedVoltage(int channel, float voltage);
    // Set a per-tick drift rate (volts/tick) to model degradation, leakage,
    // a weak connection, charging, etc.
    void setSimulatedDrift(int channel, float voltsPerTick);

private:
    std::array<float, BatteryConfig::NUM_CELLS> _baseVoltage;
    std::array<float, BatteryConfig::NUM_CELLS> _drift;
    unsigned long _tick;

    float simulateCellVoltage(int channel) const;
    int   voltageToRaw(float adcPinVoltage) const;
};

#endif // ANALOG_INPUT_HAL_H
