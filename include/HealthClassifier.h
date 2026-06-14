#ifndef HEALTH_CLASSIFIER_H
#define HEALTH_CLASSIFIER_H

#include "BatteryPack.h"

// Battery pack health states, ordered roughly by severity.
enum class HealthState {
    HEALTHY,
    MINOR_IMBALANCE,
    CRITICAL_IMBALANCE,
    PACK_FAILURE
};


class HealthClassifier {
public:
    static HealthState classify(const BatteryPack& pack, const PackStats& stats);
    static const char*  toString(HealthState state);
};

#endif // HEALTH_CLASSIFIER_H
