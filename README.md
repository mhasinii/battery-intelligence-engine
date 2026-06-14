# Adaptive Multi-Cell Battery Intelligence Engine

A modular C++ engine for monitoring a 4-cell Li-ion battery pack in real
time: per-cell voltages, pack average, imbalance %, weakest/strongest cell
identification, and a 4-state health classification (`HEALTHY`,
`MINOR_IMBALANCE`, `CRITICAL_IMBALANCE`, `PACK_FAILURE`).

It is written with an embedded HAL boundary so the exact same intelligence
logic (BatteryPack + HealthClassifier) can be reused unchanged on an
Arduino/ESP32, STM32, or any MCU — only `AnalogInputHAL` needs to be swapped
for a real ADC driver.

## Architecture

```
include/
  Config.h            -> all hardware constants & health thresholds (single source of truth)
  AnalogInputHAL.h     -> ADC abstraction (volts in, volts out; simulated here)
  BatteryCell.h        -> single-cell model + safety predicates
  BatteryPack.h        -> aggregates cells, derives pack-level stats
  HealthClassifier.h   -> stateless health-state decision policy

src/
  AnalogInputHAL.cpp   -> simulated oversampled ADC reads (noise + configurable drift)
  BatteryCell.cpp
  BatteryPack.cpp
  HealthClassifier.cpp
  main.cpp             -> sample/monitor loop + console report
```

### Data flow per sample cycle
1. `AnalogInputHAL::readCellVoltage(channel)` — oversamples the ADC, converts
   the raw code to a pin voltage, then reverses the divider ratio to get the
   actual cell voltage.
2. `BatteryPack::updateCellVoltage()` — stores the latest reading per cell.
3. `BatteryPack::computeStats()` — derives total/average/min/max voltage,
   weakest/strongest cell IDs, and imbalance %.
4. `HealthClassifier::classify()` — applies the layered rules below to
   produce a `HealthState`.

### Health classification rules (in priority order)
1. **PACK_FAILURE** — any single cell is below `CELL_OVER_DISCHARGE_V`
   (2.50 V) or above `CELL_OVER_CHARGE_V` (4.35 V). A safety-critical cell
   condition fails the whole pack regardless of overall balance.
2. **CRITICAL_IMBALANCE** — pack imbalance `(Vmax - Vmin) / Vavg * 100`
   exceeds `IMBALANCE_MINOR_MAX` (5%), **or** any cell falls outside the
   normal operating window (3.00 V – 4.20 V) even if the spread looks small.
3. **MINOR_IMBALANCE** — imbalance % exceeds `IMBALANCE_HEALTHY_MAX` (1.5%)
   but stays at or below 5%.
4. **HEALTHY** — everything else.

All thresholds live in `Config.h` and can be retuned per chemistry/spec
without touching any logic.

## Building & running

Requires `g++` with C++17 support.

```bash
make        # builds build/battery_engine
make run    # builds (if needed) and runs the demo
make clean  # removes build artifacts
```

## Demo scenario

`main.cpp` starts all 4 cells balanced at 3.70 V, then applies a -0.05 V/tick
drift to Cell 3 (simulating a weak connection / elevated self-discharge).
Over 40 sample ticks the engine walks through, and logs, every health-state
transition:

```
HEALTHY -> MINOR_IMBALANCE -> CRITICAL_IMBALANCE -> PACK_FAILURE
```

Each row of output shows all 4 cell voltages, pack average, imbalance %,
the weakest/strongest cell, and the current classification.

## Porting to real hardware

Only `AnalogInputHAL` is hardware-specific. To run on an MCU:

- **Arduino/ESP32**: replace `readRaw()`'s simulation body with
  `analogRead(pin[channel])`, averaged over `SAMPLES_PER_READING` calls.
- **STM32 (HAL)**: trigger ADC conversions and read with
  `HAL_ADC_GetValue(&hadc)` for each channel.
- Update `VOLTAGE_DIVIDER_RATIO[]` and `ADC_REF_VOLTAGE` in `Config.h` to
  match your actual resistor network and ADC reference.

`BatteryCell`, `BatteryPack`, and `HealthClassifier` require no changes —
they operate purely on voltages and are independent of the sensing
mechanism, which is what makes this architecture scale to 6-, 8-, or
12-cell packs (just bump `NUM_CELLS` and supply matching divider ratios).

## Extending

- **More cells**: change `NUM_CELLS` and `VOLTAGE_DIVIDER_RATIO[]` in
  `Config.h` — everything else (`std::array` sizes, loops, stats) adapts
  automatically.
- **Temperature/current sensing**: add additional HAL channels and extend
  `BatteryCell` with the new readings; `HealthClassifier` can then add rules
  such as over-temperature or over-current cutoffs.
- **Persistent logging / telemetry**: hook into the per-tick loop in
  `main.cpp` where `PackStats` and `HealthState` are already computed each
  cycle.
