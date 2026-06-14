#include "BatteryPack.h"
#include <limits>

using namespace BatteryConfig;

BatteryPack::BatteryPack() {
    for (int i = 0; i < NUM_CELLS; ++i) {
        _cells[i] = BatteryCell(i);
    }
}

void BatteryPack::updateCellVoltage(int cellIndex, float voltage) {
    if (cellIndex >= 0 && cellIndex < NUM_CELLS) {
        _cells[cellIndex].updateVoltage(voltage);
    }
}

const BatteryCell& BatteryPack::getCell(int index) const {
    return _cells[index];
}

PackStats BatteryPack::computeStats() const {
    PackStats stats{};
    stats.totalVoltage    = 0.0f;
    stats.minVoltage      = std::numeric_limits<float>::max();
    stats.maxVoltage      = std::numeric_limits<float>::lowest();
    stats.weakestCellId   = 0;
    stats.strongestCellId = 0;

    for (const auto& cell : _cells) {
        float v = cell.getVoltage();
        stats.totalVoltage += v;

        if (v < stats.minVoltage) {
            stats.minVoltage    = v;
            stats.weakestCellId = cell.getId();
        }
        if (v > stats.maxVoltage) {
            stats.maxVoltage      = v;
            stats.strongestCellId = cell.getId();
        }
    }

    stats.averageVoltage = stats.totalVoltage / static_cast<float>(NUM_CELLS);

    stats.imbalancePercent = (stats.averageVoltage > 0.0f)
        ? ((stats.maxVoltage - stats.minVoltage) / stats.averageVoltage) * 100.0f
        : 0.0f;

    return stats;
}
