#include "AnalogInputHAL.h"
#include <cmath>
#include <algorithm>

using namespace BatteryConfig;

AnalogInputHAL::AnalogInputHAL() : _tick(0) {
    for (int i = 0; i < NUM_CELLS; ++i) {
        _baseVoltage[i] = CELL_NOMINAL_V;
        _drift[i] = 0.0f;
    }
}

void AnalogInputHAL::setSimulatedVoltage(int channel, float voltage) {
    if (channel >= 0 && channel < NUM_CELLS) {
        _baseVoltage[channel] = voltage;
    }
}

void AnalogInputHAL::setSimulatedDrift(int channel, float voltsPerTick) {
    if (channel >= 0 && channel < NUM_CELLS) {
        _drift[channel] = voltsPerTick;
    }
}

void AnalogInputHAL::advanceSimulationTick() {
    ++_tick;
    for (int i = 0; i < NUM_CELLS; ++i) {
        _baseVoltage[i] += _drift[i];
        // Clamp to a physically plausible range so the model can't diverge.
        _baseVoltage[i] = std::clamp(_baseVoltage[i], 1.5f, 4.5f);
    }
}

float AnalogInputHAL::simulateCellVoltage(int channel) const {
    // Small sinusoidal ripple (load-dependent variation) plus a bounded
    // pseudo-random sensor noise term (~+-3 mV), layered on top of the
    // channel's current resting voltage.
    float ripple = 0.004f * std::sin(0.5f * static_cast<float>(_tick) + channel);
    float noiseSeed = static_cast<float>((channel * 7 + _tick * 13) % 17);
    float noise = ((noiseSeed - 8.0f) / 8.0f) * 0.003f;
    return _baseVoltage[channel] + ripple + noise;
}

int AnalogInputHAL::voltageToRaw(float adcPinVoltage) const {
    adcPinVoltage = std::clamp(adcPinVoltage, 0.0f, ADC_REF_VOLTAGE);
    return static_cast<int>((adcPinVoltage / ADC_REF_VOLTAGE) * ADC_MAX_VALUE);
}

int AnalogInputHAL::readRaw(int channel) const {
    if (channel < 0 || channel >= NUM_CELLS) return 0;

    // Oversample to reduce quantization/noise impact, as a real ADC driver
    // would (averaging SAMPLES_PER_READING consecutive conversions).
    long accumulator = 0;
    for (int s = 0; s < SAMPLES_PER_READING; ++s) {
        float cellVoltage   = simulateCellVoltage(channel);
        float adcPinVoltage = cellVoltage / VOLTAGE_DIVIDER_RATIO[channel];
        accumulator += voltageToRaw(adcPinVoltage);
    }
    return static_cast<int>(accumulator / SAMPLES_PER_READING);
}

float AnalogInputHAL::readCellVoltage(int channel) const {
    if (channel < 0 || channel >= NUM_CELLS) return 0.0f;

    int raw = readRaw(channel);
    float adcPinVoltage = (static_cast<float>(raw) / ADC_MAX_VALUE) * ADC_REF_VOLTAGE;
    return adcPinVoltage * VOLTAGE_DIVIDER_RATIO[channel];
}
