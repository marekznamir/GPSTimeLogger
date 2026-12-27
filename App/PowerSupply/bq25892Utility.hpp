#pragma once

#include <cstdint>
#include <type_traits>

namespace app::bq25892
{

inline constexpr uint8_t bq25892I2cAddress = 0x6B;

enum class VbusStat {
    NoInput    = 0b000,
    UsbHostSdp = 0b001,
    Adapter    = 0b010, // bq25892: 3.25 A adapter
    Otg        = 0b111,
};

enum class ChrgStat : uint8_t {
    NotCharging           = 0b00,
    PreCharge             = 0b01, // VBAT < VBATLOWV
    FastCharging          = 0b10,
    ChargeTerminationDone = 0b11,
};

enum class ChrgFault : uint8_t {
    Normal             = 0b00,
    InputFault         = 0b01, // VBUS > VACOV or VBAT < VBUS < VVBUSMIN
    ThermalShutdown    = 0b10,
    SafetyTimerExpired = 0b11,
};

enum class NtcFault : uint8_t {
    Normal = 0b000,
    TsWarm = 0b010, // Buck mode only
    TsCool = 0b011, // Buck mode only
    TsCold = 0b101,
    TsHot  = 0b110,
};

/// REG0B (0x0B): System and charging status (Read-only).
struct REG0B {
    static constexpr uint8_t kAddress = 0x0B;

    uint8_t vsys_stat : 1; // [0]   1 = In VSYSMIN regulation (BAT < VSYSMIN)
    uint8_t           : 1; // [1]   Reserved (always reads 0)
    uint8_t pg_stat   : 1; // [2]   1 = Power Good
    uint8_t chrg_stat : 2; // [4:3] Charging status (ChrgStat)
    uint8_t vbus_stat : 3; // [7:5] VBUS status (VbusStat)
};

/// REG0C (0x0C): Fault status (Read-only, single-read only; read twice consecutively for current faults).
struct REG0C {
    static constexpr uint8_t kAddress = 0x0C;

    uint8_t ntc_fault      : 3; // [2:0] NTC thermistor fault (NtcFault)
    uint8_t bat_fault      : 1; // [3]   1 = BATOVP (VBAT > VBATOVP)
    uint8_t chrg_fault     : 2; // [5:4] Charge fault (ChrgFault)
    uint8_t boost_fault    : 1; // [6]   1 = Boost OTG fault
    uint8_t watchdog_fault : 1; // [7]   1 = Watchdog timer expired
};

/// REG0E (0x0E): Thermal regulation status and battery voltage ADC (Read-only).
struct REG0E {
    static constexpr uint8_t kAddress = 0x0E;

    uint8_t batv       : 7; // [6:0] VBAT ADC = 2304 mV + batv * 20 mV
    uint8_t therm_stat : 1; // [7]   1 = In thermal regulation

    constexpr uint16_t vbatMv() const noexcept
    {
        return static_cast<uint16_t>(2304U + static_cast<uint16_t>(batv) * 20U);
    }
};

/// REG0F (0x0F): System voltage ADC (Read-only).
struct REG0F {
    static constexpr uint8_t kAddress = 0x0F;

    uint8_t sysv : 7; // [6:0] VSYS ADC = 2304 mV + sysv * 20 mV
    uint8_t      : 1; // [7]   Reserved (always reads 0)

    constexpr uint16_t vsysMv() const noexcept
    {
        return static_cast<uint16_t>(2304U + static_cast<uint16_t>(sysv) * 20U);
    }
};

/// REG10 (0x10): TS thermistor voltage as percentage of REGN ADC (Read-only).
struct REG10 {
    static constexpr uint8_t kAddress = 0x10;

    uint8_t tspct : 7; // [6:0] TS% = 21% + tspct * 0.465%
    uint8_t       : 1; // [7]   Reserved (always reads 0)

    constexpr float tsPercent() const noexcept
    {
        return 21.0f + static_cast<float>(tspct) * 0.465f;
    }
};

/// REG11 (0x11): VBUS good status and VBUS voltage ADC (Read-only).
struct REG11 {
    static constexpr uint8_t kAddress = 0x11;

    uint8_t vbusv   : 7; // [6:0] VBUS ADC = 2600 mV + vbusv * 100 mV
    uint8_t vbus_gd : 1; // [7]   1 = VBUS attached and passed poor-source qualification

    constexpr uint16_t vbusMv() const noexcept
    {
        return static_cast<uint16_t>(2600U + static_cast<uint16_t>(vbusv) * 100U);
    }
};

/// REG12 (0x12): Battery charge current ADC (Read-only).
struct REG12 {
    static constexpr uint8_t kAddress = 0x12;

    uint8_t ichgr : 7; // [6:0] IBAT charge ADC = ichgr * 50 mA (0 in non-charge modes)
    uint8_t       : 1; // [7]   Unused (always reads 0)

    constexpr uint16_t ichgMa() const noexcept
    {
        return static_cast<uint16_t>(static_cast<uint16_t>(ichgr) * 50U);
    }
};

/// REG13 (0x13): DPM status and active ICO input current limit (Read-only).
struct REG13 {
    static constexpr uint8_t kAddress = 0x13;

    uint8_t idpm_lim  : 6; // [5:0] Active ICO input current limit = 100 mA + idpm_lim * 50 mA
    uint8_t idpm_stat : 1; // [6]   1 = In IINDPM
    uint8_t vdpm_stat : 1; // [7]   1 = In VINDPM

    constexpr uint16_t idpmLimitMa() const noexcept
    {
        return static_cast<uint16_t>(100U + static_cast<uint16_t>(idpm_lim) * 50U);
    }
};

/// REG14 (0x14): Device part number, revision, ICO status, and register reset.
struct REG14 {
    static constexpr uint8_t kAddress = 0x14;

    uint8_t dev_rev       : 2; // [1:0] Device revision (01)
    uint8_t ts_profile    : 1; // [2]   Temperature profile (1 = JEITA default)
    uint8_t pn            : 3; // [5:3] Part number (000 = bq25892, 011 = bq25890)
    uint8_t ico_optimized : 1; // [6]   1 = Maximum input current detected
    uint8_t reg_rst       : 1; // [7]   1 = Reset registers and safety timer (R/W)
};

/// Generic raw-byte / bitfield overlay for single-register I2C transfers.
template <typename Reg>
union Register {
    static_assert(sizeof(Reg) == 1);
    Reg bits;
    uint8_t raw;
};

/// Multi-read overlay for contiguous ADC registers REG0E..REG12 (5 bytes).
union AdcRegisters {
    static constexpr uint8_t kStartAddress = REG0E::kAddress;

    struct Fields {
        REG0E reg0e;
        REG0F reg0f;
        REG10 reg10;
        REG11 reg11;
        REG12 reg12;
    } fields;

    uint8_t raw[sizeof(Fields)];
};

} // namespace app::bq25892