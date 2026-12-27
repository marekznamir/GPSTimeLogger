#pragma once

#include <cstdint>
#include "PowerSupply/bq25892Utility.hpp"

namespace app::bq25892
{

/// Snapshot of the most relevant bq25892 charger and battery telemetry.
struct DeviceState {
    uint16_t vbatMv{0};
    uint16_t vbusMv{0};
    uint16_t ichgMa{0};

    ChrgStat chrgStat{ChrgStat::NotCharging};
    ChrgFault chrgFault{ChrgFault::Normal};
    NtcFault ntcFault{NtcFault::Normal};

    bool powerGood{false};
    bool vbusAttached{false};
    bool lowBattery{false};
    bool thermalThrottled{false};
    bool batFault{false};
    bool watchdogExpired{false};
    bool valid{false};
};

DeviceState& stateStorage();

/// Verifies device ID and configures continuous 1 s ADC with I2C watchdog disabled.
bool init();

/// Reads bq25892 status, faults (2x REG0C), and ADC registers to update state.
bool handleInterrupt(DeviceState& state);

} // namespace app::bq25892
