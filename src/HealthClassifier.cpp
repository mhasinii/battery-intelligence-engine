#include "HealthClassifier.h"

using namespace BatteryConfig;

HealthState HealthClassifier::classify(const BatteryPack& pack, const PackStats& stats) {
    // --- Priority 1: safety-critical cell conditions -----------------------
    // Any single cell outside its absolute electrical limits is a pack
    // failure regardless of how balanced the rest of the pack looks - an
    // over-discharged or over-charged cell is a fire/damage risk on its own.
    for (int i = 0; i < NUM_CELLS; ++i) {
        const BatteryCell& cell = pack.getCell(i);
        if (cell.isOverDischarged() || cell.isOverCharged()) {
            return HealthState::PACK_FAILURE;
        }
    }

    // --- Priority 2: severe pack-wide imbalance -----------------------------
    if (stats.imbalancePercent > IMBALANCE_MINOR_MAX) {
        return HealthState::CRITICAL_IMBALANCE;
    }

    // --- Priority 3: any cell outside the normal (but not yet dangerous) ----
    //                 operating window also signals a critical condition,
    //                 even if the spread between cells looks small.
    for (int i = 0; i < NUM_CELLS; ++i) {
        if (!pack.getCell(i).isWithinSafeRange()) {
            return HealthState::CRITICAL_IMBALANCE;
        }
    }

    // --- Priority 4: mild imbalance -----------------------------------------
    if (stats.imbalancePercent > IMBALANCE_HEALTHY_MAX) {
        return HealthState::MINOR_IMBALANCE;
    }

    // --- Default: everything within tolerance -------------------------------
    return HealthState::HEALTHY;
}

const char* HealthClassifier::toString(HealthState state) {
    switch (state) {
        case HealthState::HEALTHY:            return "HEALTHY";
        case HealthState::MINOR_IMBALANCE:    return "MINOR_IMBALANCE";
        case HealthState::CRITICAL_IMBALANCE: return "CRITICAL_IMBALANCE";
        case HealthState::PACK_FAILURE:       return "PACK_FAILURE";
        default:                              return "UNKNOWN";
    }
}
