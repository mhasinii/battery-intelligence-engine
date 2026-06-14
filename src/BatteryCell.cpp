#include "BatteryCell.h"

using namespace BatteryConfig;

BatteryCell::BatteryCell(int id, float initialVoltage)
    : _id(id), _voltage(initialVoltage) {}

void BatteryCell::updateVoltage(float voltage) {
    _voltage = voltage;
}

float BatteryCell::getVoltage() const {
    return _voltage;
}

int BatteryCell::getId() const {
    return _id;
}

bool BatteryCell::isOverDischarged() const {
    return _voltage < CELL_OVER_DISCHARGE_V;
}

bool BatteryCell::isOverCharged() const {
    return _voltage > CELL_OVER_CHARGE_V;
}

bool BatteryCell::isWithinSafeRange() const {
    return _voltage >= CELL_SAFE_LOW_V && _voltage <= CELL_FULL_CHARGE_V;
}
