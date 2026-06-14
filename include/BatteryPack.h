#ifndef BATTERY_PACK_H
#define BATTERY_PACK_H

#include <array>
#include "BatteryCell.h"
#include "Config.h"

// Snapshot of pack-level derived metrics for one sampling cycle.
struct PackStats {
    float totalVoltage;     // sum of all cell voltages
    float averageVoltage;   // totalVoltage / NUM_CELLS
    float minVoltage;       // weakest cell's voltage
    float maxVoltage;       // strongest cell's voltage
    int   weakestCellId;    // 0-based index of the weakest cell
    int   strongestCellId;  // 0-based index of the strongest cell
    float imbalancePercent; // (max - min) / average * 100
};


class BatteryPack {
public:
    BatteryPack();

    void updateCellVoltage(int cellIndex, float voltage);
    const BatteryCell& getCell(int index) const;

    PackStats computeStats() const;

private:
    std::array<BatteryCell, BatteryConfig::NUM_CELLS> _cells;
};

#endif // BATTERY_PACK_H
