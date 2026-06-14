#include <iostream>
#include <iomanip>
#include <string>
#include <thread>
#include <chrono>

#include "Config.h"
#include "AnalogInputHAL.h"
#include "BatteryPack.h"
#include "HealthClassifier.h"

using namespace BatteryConfig;

namespace {

void printHeader() {
    std::cout << std::left
              << std::setw(6)  << "Tick"
              << std::setw(10) << "Cell1(V)"
              << std::setw(10) << "Cell2(V)"
              << std::setw(10) << "Cell3(V)"
              << std::setw(10) << "Cell4(V)"
              << std::setw(10) << "Avg(V)"
              << std::setw(10) << "Imbal(%)"
              << std::setw(8)  << "Weak"
              << std::setw(8)  << "Strong"
              << "State"
              << "\n";
    std::cout << std::string(96, '-') << "\n";
}

void printReport(unsigned long tick, const BatteryPack& pack,
                  const PackStats& stats, HealthState state) {
    std::cout << std::left << std::fixed << std::setprecision(3);
    std::cout << std::setw(6) << tick;
    for (int i = 0; i < NUM_CELLS; ++i) {
        std::cout << std::setw(10) << pack.getCell(i).getVoltage();
    }
    std::cout << std::setw(10) << stats.averageVoltage
              << std::setprecision(2)
              << std::setw(10) << stats.imbalancePercent
              << std::setw(8)  << ("C" + std::to_string(stats.weakestCellId + 1))
              << std::setw(8)  << ("C" + std::to_string(stats.strongestCellId + 1))
              << HealthClassifier::toString(state)
              << "\n";
}

} // namespace

int main() {
    AnalogInputHAL hal;
    BatteryPack pack;

    // --- Demo scenario setup -------------------------------------------
    // All cells start balanced at nominal voltage.
    for (int i = 0; i < NUM_CELLS; ++i) {
        hal.setSimulatedVoltage(i, CELL_NOMINAL_V);
    }
    // Cell 3 (index 2) has a developing weak connection / elevated
    // self-discharge, so its voltage steadily drifts downward. This drives
    // the pack through Healthy -> Minor Imbalance -> Critical Imbalance ->
    // Pack Failure (over-discharge) over the course of the run.
    hal.setSimulatedDrift(2, -0.05f);

    std::cout << "Adaptive Multi-Cell Battery Intelligence Engine\n";
    std::cout << "4-cell pack monitor | " << SAMPLES_PER_READING
              << "x oversampled ADC simulation | "
              << ADC_RESOLUTION_BITS << "-bit ADC @ "
              << ADC_REF_VOLTAGE << "V ref\n\n";
    printHeader();

    constexpr unsigned long TOTAL_TICKS = 40;
    HealthState lastState = HealthState::HEALTHY;

    for (unsigned long tick = 0; tick <= TOTAL_TICKS; ++tick) {
        // 1. Read all channels through the HAL (volts, divider already applied)
        for (int i = 0; i < NUM_CELLS; ++i) {
            float voltage = hal.readCellVoltage(i);
            pack.updateCellVoltage(i, voltage);
        }

        // 2. Derive pack-level statistics
        PackStats stats = pack.computeStats();

        // 3. Classify overall health
        HealthState state = HealthClassifier::classify(pack, stats);

        printReport(tick, pack, stats, state);

        // Flag transitions so they're easy to spot in the log
        if (state != lastState) {
            std::cout << "  -> State transition: "
                      << HealthClassifier::toString(lastState) << " => "
                      << HealthClassifier::toString(state) << "\n";
            lastState = state;
        }

        // 4. Advance the simulated environment by one sample period
        hal.advanceSimulationTick();
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    return 0;
}
