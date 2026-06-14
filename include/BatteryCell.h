#ifndef BATTERY_CELL_H
#define BATTERY_CELL_H

#include "Config.h"


class BatteryCell {
public:
    explicit BatteryCell(int id = 0, float initialVoltage = BatteryConfig::CELL_NOMINAL_V);

    void  updateVoltage(float voltage);
    float getVoltage() const;
    int   getId() const;

    // Below the absolute safety floor - irreversible chemical damage risk.
    bool isOverDischarged() const;
    // Above the absolute safety ceiling - thermal runaway risk.
    bool isOverCharged() const;
    // Within the normal (non-failure) operating window.
    bool isWithinSafeRange() const;

private:
    int   _id;
    float _voltage;
};

#endif // BATTERY_CELL_H
