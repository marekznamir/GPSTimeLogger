#include "PowerSupply/bq25892.hpp"
#include "Interface/PowerSupplyPort.hpp"
#include "PowerSupply/bq25892Utility.hpp"

#include <algorithm>
#include <iterator>

namespace app::bq25892
{

namespace
{

namespace ps = app::port::powersupply;

constexpr uint8_t kReg02Addr = 0x02;
constexpr uint8_t kReg07Addr = 0x07;
constexpr uint8_t kReg02ConvRateMask = 0x40U;
constexpr uint8_t kReg07WatchdogMask = 0x30U;
constexpr uint8_t kPartNumberBq25892 = 0b000;

struct BatteryThreshold {
    uint16_t riseMv;
    uint16_t fallMv;
};

constexpr BatteryThreshold kBatteryThresholds[] = {
    { 3700U, 3640U }, // 0 <-> 1
    { 3880U, 3820U }, // 1 <-> 2
    { 4060U, 4000U }, // 2 <-> 3
};

constexpr uint8_t kMaxBatteryLevel = static_cast<uint8_t>(std::size(kBatteryThresholds));

bool configureCharger()
{
    uint8_t reg07 = 0;
    if (!ps::readRegisters(bq25892I2cAddress, kReg07Addr, &reg07, 1))
    {
        return false;
    }

    // Disable I2C watchdog (bits [5:4] = 00) so host settings persist without periodic WD_RST.
    const uint8_t nextReg07 = static_cast<uint8_t>(reg07 & static_cast<uint8_t>(~kReg07WatchdogMask));
    if (nextReg07 != reg07 && !ps::writeRegister(bq25892I2cAddress, kReg07Addr, nextReg07))
    {
        return false;
    }

    uint8_t reg02 = 0;
    if (!ps::readRegisters(bq25892I2cAddress, kReg02Addr, &reg02, 1))
    {
        return false;
    }

    // Enable continuous 1 s ADC conversion so REG0E..REG12 stay up to date.
    const uint8_t nextReg02 = static_cast<uint8_t>(reg02 | kReg02ConvRateMask);
    if (nextReg02 != reg02 && !ps::writeRegister(bq25892I2cAddress, kReg02Addr, nextReg02))
    {
        return false;
    }

    return true;
}

} // namespace

DeviceState& stateStorage()
{
    static DeviceState state{};
    return state;
}

bool init()
{
    Register<REG14> reg14{};
    if (!ps::readRegisters(bq25892I2cAddress, REG14::kAddress, &reg14.raw, 1))
    {
        return false;
    }

    if (reg14.bits.pn != kPartNumberBq25892)
    {
        return false;
    }

    return configureCharger();
}

bool handleInterrupt(DeviceState& state)
{
    Register<REG0B> reg0b{};
    if (!ps::readRegisters(bq25892I2cAddress, REG0B::kAddress, &reg0b.raw, 1))
    {
        return false;
    }

    // Datasheet 9.2.9.3: read REG0C twice consecutively (1st clears latched faults, 2nd gives current state).
    Register<REG0C> reg0cLatched{};
    Register<REG0C> reg0cLive{};
    if (!ps::readRegisters(bq25892I2cAddress, REG0C::kAddress, &reg0cLatched.raw, 1) ||
        !ps::readRegisters(bq25892I2cAddress, REG0C::kAddress, &reg0cLive.raw, 1))
    {
        return false;
    }

    const bool watchdogExpired = (reg0cLatched.bits.watchdog_fault != 0U) || (reg0cLive.bits.watchdog_fault != 0U);
    if (watchdogExpired)
    {
        configureCharger();
    }

    AdcRegisters adc{};
    if (!ps::readRegisters(bq25892I2cAddress, AdcRegisters::kStartAddress, adc.raw, sizeof(adc.raw)))
    {
        return false;
    }

    state.vbatMv = adc.fields.reg0e.vbatMv();
    state.vbusMv = (adc.fields.reg11.vbus_gd != 0U) ? adc.fields.reg11.vbusMv() : 0U;
    state.ichgMa = adc.fields.reg12.ichgMa();

    state.chrgStat = static_cast<ChrgStat>(reg0b.bits.chrg_stat);
    state.chrgFault = static_cast<ChrgFault>(reg0cLive.bits.chrg_fault);
    state.ntcFault = static_cast<NtcFault>(reg0cLive.bits.ntc_fault);

    state.powerGood = (reg0b.bits.pg_stat != 0U);
    state.vbusAttached = (adc.fields.reg11.vbus_gd != 0U);
    state.lowBattery = (reg0b.bits.vsys_stat != 0U);
    state.thermalThrottled = (adc.fields.reg0e.therm_stat != 0U);
    state.batFault = (reg0cLive.bits.bat_fault != 0U);
    state.watchdogExpired = watchdogExpired;
    state.valid = true;

    return true;
}

bool isBatteryCharging(const DeviceState& state)
{
    return state.valid &&
           (state.chrgStat == ChrgStat::PreCharge ||
            state.chrgStat == ChrgStat::FastCharging);
}

uint8_t computeBatteryLevel(const DeviceState& state, uint8_t prevLevel, bool hasPrevLevel)
{
    if (!state.valid || state.lowBattery)
    {
        return 0U;
    }

    if (state.chrgStat == ChrgStat::ChargeTerminationDone)
    {
        return kMaxBatteryLevel;
    }

    uint8_t level = hasPrevLevel ? std::min(prevLevel, kMaxBatteryLevel) : 0U;

    while (level < kMaxBatteryLevel && state.vbatMv >= kBatteryThresholds[level].riseMv)
    {
        ++level;
    }
    while (level > 0U && state.vbatMv < kBatteryThresholds[level - 1U].fallMv)
    {
        --level;
    }

    if (isBatteryCharging(state) && level == kMaxBatteryLevel)
    {
        return kMaxBatteryLevel - 1U;
    }

    return level;
}

} // namespace app::bq25892
