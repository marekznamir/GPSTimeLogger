#include "Port/Win32PowerSupply.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>

#include "task.h"

namespace platform::win32
{

namespace
{

namespace fs = std::filesystem;

constexpr uint8_t kReg00Default = 0x48;
constexpr uint8_t kReg01Default = 0x06;
constexpr uint8_t kReg02Default = 0x1D;
constexpr uint8_t kReg03Default = 0x1A;
constexpr uint8_t kReg04Default = 0x20;
constexpr uint8_t kReg05Default = 0x13;
constexpr uint8_t kReg06Default = 0x5E;
constexpr uint8_t kReg07Default = 0x9D;
constexpr uint8_t kReg08Default = 0x03;
constexpr uint8_t kReg09Default = 0x44;
constexpr uint8_t kReg0ADefault = 0x73;
constexpr uint8_t kReg0DDefault = 0x12;
constexpr uint8_t kReg14Default = 0x05; // PN=000 (bq25892), TS_PROFILE=1 (JEITA), DEV_REV=01

constexpr uint8_t kReg0CAddr = app::bq25892::REG0C::kAddress;
constexpr uint8_t kFaultMaskNoNtc = 0xF8U;
constexpr uint8_t kFaultMaskWatchdog = 0x80U;
constexpr uint8_t kFaultMaskNtc = 0x07U;

const std::array<Bq25892TestFrame, 6> kDefaultScenario = {{
    // 0: Battery discharging (nominal)
    {
        .vbatMv = 3950, .vsysMv = 3950, .vbusMv = 0, .ichgMa = 0, .tsPercent = 50.0f,
        .vbusStat = app::bq25892::VbusStat::NoInput,
        .chrgStat = app::bq25892::ChrgStat::NotCharging,
        .pgStat = false, .vsysStat = false, .vbusGd = false,
    },
    // 1: Low battery in VSYSMIN regulation
    {
        .vbatMv = 3350, .vsysMv = 3500, .vbusMv = 0, .ichgMa = 0, .tsPercent = 51.0f,
        .vbusStat = app::bq25892::VbusStat::NoInput,
        .chrgStat = app::bq25892::ChrgStat::NotCharging,
        .pgStat = false, .vsysStat = true, .vbusGd = false,
    },
    // 2: USB 5 V attached, pre-charge
    {
        .vbatMv = 2900, .vsysMv = 3500, .vbusMv = 5000, .ichgMa = 128, .tsPercent = 49.0f,
        .vbusStat = app::bq25892::VbusStat::UsbHostSdp,
        .chrgStat = app::bq25892::ChrgStat::PreCharge,
        .pgStat = true, .vsysStat = true, .vbusGd = true,
        .idpmLimMa = 500,
    },
    // 3: USB-C PD 9 V fast charging
    {
        .vbatMv = 3780, .vsysMv = 3830, .vbusMv = 9000, .ichgMa = 2000, .tsPercent = 46.0f,
        .vbusStat = app::bq25892::VbusStat::Adapter,
        .chrgStat = app::bq25892::ChrgStat::FastCharging,
        .pgStat = true, .vsysStat = false, .vbusGd = true,
        .idpmLimMa = 3000, .icoOptimized = true,
    },
    // 4: Charge termination done
    {
        .vbatMv = 4200, .vsysMv = 4250, .vbusMv = 9000, .ichgMa = 0, .tsPercent = 48.0f,
        .vbusStat = app::bq25892::VbusStat::Adapter,
        .chrgStat = app::bq25892::ChrgStat::ChargeTerminationDone,
        .pgStat = true, .vsysStat = false, .vbusGd = true,
        .idpmLimMa = 3000, .icoOptimized = true,
    },
    // 5: NTC hot fault while VBUS present
    {
        .vbatMv = 4050, .vsysMv = 4100, .vbusMv = 9000, .ichgMa = 0, .tsPercent = 30.0f,
        .vbusStat = app::bq25892::VbusStat::Adapter,
        .chrgStat = app::bq25892::ChrgStat::NotCharging,
        .pgStat = true, .vsysStat = false, .vbusGd = true,
        .chrgFault = app::bq25892::ChrgFault::Normal,
        .ntcFault = app::bq25892::NtcFault::TsHot,
    },
}};

uint64_t currentTimeMs()
{
    return GetTickCount64();
}

uint8_t encodeAdcStep(uint16_t value, uint16_t offset, uint16_t step, uint16_t maxVal)
{
    const uint16_t clamped = std::clamp(value, offset, maxVal);
    return static_cast<uint8_t>(((clamped - offset + (step / 2U)) / step) & 0x7FU);
}

uint8_t encodeTsPercent(float tsPercent)
{
    const float clamped = std::clamp(tsPercent, 21.0f, 80.055f);
    const long step = std::lround((clamped - 21.0f) / 0.465f);
    return static_cast<uint8_t>(std::clamp(step, 0L, 127L) & 0x7FL);
}

uint16_t decodeIinlimMa(uint8_t reg00)
{
    return static_cast<uint16_t>(100U + static_cast<uint16_t>(reg00 & 0x3FU) * 50U);
}

uint16_t decodeIchgMaxMa(uint8_t reg04)
{
    const uint8_t code = std::min<uint8_t>(reg04 & 0x7FU, 0b1001111U); // Clamped to 5056 mA
    return static_cast<uint16_t>(code) * 64U;
}

fs::path getExecutableDirectory()
{
    std::array<wchar_t, MAX_PATH> modulePath{};
    const DWORD length = GetModuleFileNameW(nullptr, modulePath.data(), static_cast<DWORD>(modulePath.size()));
    if (length == 0 || length >= modulePath.size())
    {
        return {};
    }
    return fs::path(modulePath.data()).parent_path();
}

fs::path findDataFile(const wchar_t* fileName)
{
    if (fileName == nullptr || fileName[0] == L'\0')
    {
        return {};
    }

    const fs::path exeDir = getExecutableDirectory();
    const fs::path cwd = fs::current_path();
    const std::array<fs::path, 3> candidates = {
        exeDir.empty() ? fs::path{} : (exeDir / L"data" / fileName),
        cwd / L"Platform" / L"WIN32" / L"data" / fileName,
        cwd / L"data" / fileName,
    };

    for (const auto& candidate : candidates)
    {
        std::error_code ec{};
        if (!candidate.empty() && fs::is_regular_file(candidate, ec))
        {
            return candidate;
        }
    }
    return {};
}

} // namespace

Win32PowerSupply& Win32PowerSupply::instance()
{
    static Win32PowerSupply inst;
    return inst;
}

TaskHandle_t Win32PowerSupply::findTaskHandleByName(const char* taskName)
{
    if (taskName == nullptr || taskName[0] == '\0')
    {
        return nullptr;
    }

    const UBaseType_t taskCount = uxTaskGetNumberOfTasks();
    if (taskCount == 0U)
    {
        return nullptr;
    }

    std::vector<TaskStatus_t> statuses(taskCount);
    const UBaseType_t captured = uxTaskGetSystemState(statuses.data(), taskCount, nullptr);
    const std::size_t maxCompareLen = configMAX_TASK_NAME_LEN - 1U;

    for (UBaseType_t i = 0; i < captured; ++i)
    {
        if (std::strncmp(statuses[i].pcTaskName, taskName, maxCompareLen) == 0 &&
            (std::strlen(taskName) >= maxCompareLen || statuses[i].pcTaskName[std::strlen(taskName)] == '\0'))
        {
            return statuses[i].xHandle;
        }
    }

    return nullptr;
}

bool Win32PowerSupply::notifyPowerSupplyTask(uint32_t notifyBits)
{
    TaskHandle_t psHandle = findTaskHandleByName("power_supply_task");
    if (psHandle == nullptr)
    {
        return false;
    }

    return xTaskNotifyIndexed(psHandle, app::UX_INDEX_TO_WAIT_ON__PS_TASK, notifyBits, eSetBits) == pdPASS;
}

Win32PowerSupply::Win32PowerSupply()
{
    reset();
}

void Win32PowerSupply::reset()
{
    std::lock_guard<std::mutex> lock(_mutex);
    resetConfigDefaultsLocked(true);
    _activeFrame = kDefaultScenario[0];
    _replayIndex = 0;
    _hostMode = false;
    _intSuppressedByFault = false;
    _latchedFaults = kFaultMaskWatchdog; // POR starts in Default Mode with watchdog expired
    _liveFaults = kFaultMaskWatchdog;
    _liveNtcFault = 0;
    _oneShotPending = false;
    _lastContinuousAdcMs = currentTimeMs();
    _lastWatchdogFeedMs = _lastContinuousAdcMs;
    std::fill(_regs.begin() + 0x0E, _regs.begin() + 0x13, 0x00U); // ADC registers stay 0 until converted
    _regs[0x13] = 0x00U;
    _regs[0x14] = kReg14Default;
    updateDerivedStatusLocked();
}

bool Win32PowerSupply::start(bool enableReplayTask)
{
    loadFramesFromFile();

    if (!enableReplayTask || _task.handle() != nullptr)
    {
        return true;
    }

    return _task.start(kTaskName, kTaskPriority, taskEntry, this);
}

void Win32PowerSupply::setInterruptCallback(InterruptCallback callback)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _interruptCallback = std::move(callback);
}

void Win32PowerSupply::setStepPeriodMs(uint32_t periodMs)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _stepPeriodMs = std::max<uint32_t>(periodMs, 100U);
}

void Win32PowerSupply::setReplayPaused(bool paused)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _replayPaused = paused;
}

void Win32PowerSupply::triggerScenarioStep(std::size_t stepIndex)
{
    InterruptCallback cb{};
    {
        std::lock_guard<std::mutex> lock(_mutex);
        const uint64_t nowMs = currentTimeMs();
        if (!_rawReplayFrames.empty())
        {
            const std::size_t idx = stepIndex % _rawReplayFrames.size();
            _replayIndex = idx;
            applyRawReplayFrameLocked(idx);
            return;
        }

        const std::size_t idx = stepIndex % kDefaultScenario.size();
        _replayIndex = idx;
        if (applyTestFrameLocked(kDefaultScenario[idx], true, nowMs) && _interruptCallback)
        {
            cb = _interruptCallback;
        }
    }
    if (cb)
    {
        cb();
    }
}

bool Win32PowerSupply::readRegisters(uint8_t devAddr7, uint8_t regAddr, uint8_t* data, std::size_t len)
{
    if (devAddr7 != kI2cAddress || data == nullptr || len == 0)
    {
        return false;
    }

    // Datasheet 9.2.16.7: REG0C does not support multi-read or multi-write.
    if (len > 1 && regAddr <= kReg0CAddr && (static_cast<std::size_t>(regAddr) + len) > kReg0CAddr)
    {
        std::cerr << "[Win32PowerSupply] Invalid multi-read across REG0C (0x0C)." << std::endl;
        return false;
    }

    std::lock_guard<std::mutex> lock(_mutex);
    serviceTimersLocked(currentTimeMs());

    for (std::size_t i = 0; i < len; ++i)
    {
        const std::size_t addr = static_cast<std::size_t>(regAddr) + i;
        if (addr >= kRegisterCount)
        {
            data[i] = 0xFFU; // Datasheet 9.2.16: reads beyond REG14 return 0xFF
            continue;
        }

        if (addr == kReg0CAddr)
        {
            // Datasheet 9.2.9.3: 1st read reports latched faults and clears them; 2nd reports current faults.
            data[i] = static_cast<uint8_t>(_latchedFaults | _liveFaults | _liveNtcFault);
            _latchedFaults = 0;
            _intSuppressedByFault = false;
        }
        else
        {
            data[i] = _regs[addr];
        }
    }

    return true;
}

bool Win32PowerSupply::writeRegister(uint8_t devAddr7, uint8_t regAddr, uint8_t value)
{
    if (devAddr7 != kI2cAddress || regAddr >= kRegisterCount)
    {
        return false;
    }

    // Read-only status and ADC registers (REG0B, REG0C, REG0E..REG13).
    if (regAddr == 0x0B || regAddr == 0x0C || (regAddr >= 0x0E && regAddr <= 0x13))
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(_mutex);
    const uint64_t nowMs = currentTimeMs();
    serviceTimersLocked(nowMs);

    // Datasheet 9.3.1: any I2C write transitions to Host Mode and refreshes watchdog.
    _hostMode = true;
    _lastWatchdogFeedMs = nowMs;
    _liveFaults &= static_cast<uint8_t>(~kFaultMaskWatchdog);

    switch (regAddr)
    {
        case 0x02:
        {
            const bool reqOneShot = (value & 0x80U) != 0U;
            const bool reqContinuous = (value & 0x40U) != 0U;
            uint8_t next = static_cast<uint8_t>(value & static_cast<uint8_t>(~0x02U)); // FORCE_DPDM self-clears
            if (reqContinuous)
            {
                next |= 0x80U; // CONV_START stays high during continuous conversion
                _oneShotPending = false;
                _lastContinuousAdcMs = nowMs;
                _regs[0x02] = next;
                latchAdcRegistersLocked();
            }
            else if (reqOneShot)
            {
                _oneShotPending = true;
                _oneShotStartMs = nowMs;
                _regs[0x02] = next;
                if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
                {
                    latchAdcRegistersLocked();
                    _regs[0x02] &= static_cast<uint8_t>(~0x80U);
                    _oneShotPending = false;
                }
            }
            else
            {
                _oneShotPending = false;
                _regs[0x02] = next;
            }
            break;
        }
        case 0x03:
            _regs[0x03] = static_cast<uint8_t>(value & static_cast<uint8_t>(~0x41U)); // WD_RST self-clears, bit 0 reserved
            break;
        case 0x09:
            _regs[0x09] = static_cast<uint8_t>(value & static_cast<uint8_t>(~0x83U)); // FORCE_ICO & PUMPX self-clear
            break;
        case 0x0D:
            if ((value & 0x80U) != 0U)
            {
                _regs[0x0D] = std::max<uint8_t>(value, 0x8DU); // Clamp VINDPM >= 3.9 V when FORCE_VINDPM=1
            }
            else
            {
                // VINDPM[6:0] is read-only when FORCE_VINDPM=0
                _regs[0x0D] = static_cast<uint8_t>(_regs[0x0D] & 0x7FU);
            }
            break;
        case 0x14:
            if ((value & 0x80U) != 0U)
            {
                resetConfigDefaultsLocked(true);
                _hostMode = false;
                _liveFaults = kFaultMaskWatchdog;
                _latchedFaults |= kFaultMaskWatchdog;
                _oneShotPending = false;
            }
            break;
        default:
            _regs[regAddr] = value;
            break;
    }

    updateDerivedStatusLocked();
    if ((_regs[0x02] & 0x40U) != 0U)
    {
        latchAdcRegistersLocked();
    }
    return true;
}

void Win32PowerSupply::pushTestFrame(const Bq25892TestFrame& frame)
{
    InterruptCallback cb{};
    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (applyTestFrameLocked(frame, true, currentTimeMs()) && _interruptCallback)
        {
            cb = _interruptCallback;
        }
    }
    if (cb)
    {
        cb();
    }
}

void Win32PowerSupply::pushRawRegisterDump(const std::array<uint8_t, kRegisterCount>& dump)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _regs = dump;
    _regs[0x14] = static_cast<uint8_t>((dump[0x14] & 0x40U) | kReg14Default);
    _liveFaults = static_cast<uint8_t>(dump[0x0C] & kFaultMaskNoNtc);
    _latchedFaults = _liveFaults;
    _liveNtcFault = static_cast<uint8_t>(dump[0x0C] & kFaultMaskNtc);
}

bool Win32PowerSupply::loadFramesFromFile(const wchar_t* fileName)
{
    const fs::path path = findDataFile(fileName);
    if (path.empty())
    {
        return false;
    }

    std::error_code ec{};
    const auto fileSize = fs::file_size(path, ec);
    if (ec || fileSize < kRegisterCount)
    {
        return false;
    }

    const std::size_t frameCount = static_cast<std::size_t>(fileSize / kRegisterCount);
    std::vector<std::array<uint8_t, kRegisterCount>> loaded(frameCount);

    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return false;
    }

    for (std::size_t i = 0; i < frameCount; ++i)
    {
        if (!file.read(reinterpret_cast<char*>(loaded[i].data()), static_cast<std::streamsize>(kRegisterCount)))
        {
            return false;
        }
    }

    std::lock_guard<std::mutex> lock(_mutex);
    _rawReplayFrames = std::move(loaded);
    _replayIndex = 0;
    return true;
}

void Win32PowerSupply::serviceTimers()
{
    std::lock_guard<std::mutex> lock(_mutex);
    serviceTimersLocked(currentTimeMs());
}

std::array<uint8_t, Win32PowerSupply::kRegisterCount> Win32PowerSupply::snapshotRegisters() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _regs;
}

void Win32PowerSupply::taskEntry(void* arg)
{
    static_cast<Win32PowerSupply*>(arg)->run();
}

void Win32PowerSupply::run()
{
    TickType_t lastWake = xTaskGetTickCount();
    uint64_t lastStepMs = currentTimeMs();
    std::size_t nextStep = 1;

    for (;;)
    {
        uint32_t stepPeriodMs = kDefaultStepPeriodMs;
        InterruptCallback cb{};

        {
            std::lock_guard<std::mutex> lock(_mutex);
            const uint64_t nowMs = currentTimeMs();
            stepPeriodMs = _stepPeriodMs;
            serviceTimersLocked(nowMs);

            if (!_replayPaused && (nowMs - lastStepMs) >= stepPeriodMs)
            {
                lastStepMs = nowMs;
                if (!_rawReplayFrames.empty())
                {
                    _replayIndex = nextStep % _rawReplayFrames.size();
                    applyRawReplayFrameLocked(_replayIndex);
                    ++nextStep;
                }
                else
                {
                    _replayIndex = nextStep % kDefaultScenario.size();
                    if (applyTestFrameLocked(kDefaultScenario[_replayIndex], true, nowMs) && _interruptCallback)
                    {
                        cb = _interruptCallback;
                    }
                    ++nextStep;
                }
            }
        }

        if (cb)
        {
            cb();
        }

        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(100));
    }
}

void Win32PowerSupply::resetConfigDefaultsLocked(bool fullReset)
{
    if (fullReset)
    {
        _regs[0x00] = kReg00Default;
        _regs[0x01] = kReg01Default;
        _regs[0x09] = kReg09Default;
        _regs[0x0D] = kReg0DDefault;
    }
    else
    {
        // Datasheet 9.3.1: watchdog expiry preserves IINLIM, VINDPM, VINDPM_OS, and BATFET_* bits.
        _regs[0x00] = static_cast<uint8_t>((_regs[0x00] & 0x3FU) | 0x40U); // EN_HIZ=0, EN_ILIM=1
        _regs[0x01] = static_cast<uint8_t>(_regs[0x01] & 0x1FU);          // Preserve VINDPM_OS
        _regs[0x09] = static_cast<uint8_t>((_regs[0x09] & 0x2CU) | 0x40U); // TMR2X_EN=1, preserve BATFET_*
    }

    _regs[0x02] = kReg02Default;
    _regs[0x03] = kReg03Default;
    _regs[0x04] = kReg04Default;
    _regs[0x05] = kReg05Default;
    _regs[0x06] = kReg06Default;
    _regs[0x07] = kReg07Default;
    _regs[0x08] = kReg08Default;
    _regs[0x0A] = kReg0ADefault;
}

bool Win32PowerSupply::applyTestFrameLocked(const Bq25892TestFrame& frame, bool notifyOnChange, uint64_t nowMs)
{
    const bool wasSuppressed = _intSuppressedByFault;
    const bool prevVbusGd = _activeFrame.vbusGd;
    const auto prevChrgStat = _activeFrame.chrgStat;
    const uint8_t prevLiveNtc = _liveNtcFault;

    _activeFrame = frame;

    const uint8_t newFaults = static_cast<uint8_t>(
        ((frame.boostFault ? 1U : 0U) << 6U) |
        ((static_cast<uint8_t>(frame.chrgFault) & 0x03U) << 4U) |
        ((frame.batFault ? 1U : 0U) << 3U)
    );
    const uint8_t prevLiveNoWatchdog = static_cast<uint8_t>(_liveFaults & static_cast<uint8_t>(~kFaultMaskWatchdog));
    const uint8_t risingFaults = static_cast<uint8_t>(newFaults & static_cast<uint8_t>(~prevLiveNoWatchdog));

    _liveFaults = static_cast<uint8_t>((_liveFaults & kFaultMaskWatchdog) | newFaults);
    _liveNtcFault = static_cast<uint8_t>(static_cast<uint8_t>(frame.ntcFault) & kFaultMaskNtc);

    const bool ntcFaultRose = (prevLiveNtc == 0U) && (_liveNtcFault != 0U);
    if (notifyOnChange && (risingFaults != 0U || ntcFaultRose))
    {
        _latchedFaults |= risingFaults;
        _intSuppressedByFault = true;
    }

    updateDerivedStatusLocked();

    if ((_regs[0x02] & 0x40U) != 0U)
    {
        _lastContinuousAdcMs = nowMs;
        latchAdcRegistersLocked();
    }

    if (!notifyOnChange)
    {
        return false;
    }

    const bool faultEvent = !wasSuppressed && (risingFaults != 0U || ntcFaultRose);
    const bool vbusChanged = prevVbusGd != frame.vbusGd;
    const bool chargeDone = prevChrgStat != frame.chrgStat &&
                            frame.chrgStat == app::bq25892::ChrgStat::ChargeTerminationDone;
    return faultEvent || vbusChanged || chargeDone;
}

void Win32PowerSupply::applyRawReplayFrameLocked(std::size_t index)
{
    const auto& dump = _rawReplayFrames[index];
    std::copy(dump.begin() + 0x0B, dump.end(), _regs.begin() + 0x0B);
    _regs[0x14] = static_cast<uint8_t>((dump[0x14] & 0x40U) | kReg14Default);
    _liveFaults = static_cast<uint8_t>(dump[0x0C] & kFaultMaskNoNtc);
    _latchedFaults |= _liveFaults;
    _liveNtcFault = static_cast<uint8_t>(dump[0x0C] & kFaultMaskNtc);
}

void Win32PowerSupply::updateDerivedStatusLocked()
{
    const bool enHiz = (_regs[0x00] & 0x80U) != 0U;
    const bool chgEnabled = (_regs[0x03] & 0x10U) != 0U && decodeIchgMaxMa(_regs[0x04]) > 0U;
    const bool ntcBlocksCharge = _liveNtcFault == static_cast<uint8_t>(app::bq25892::NtcFault::TsCold) ||
                                 _liveNtcFault == static_cast<uint8_t>(app::bq25892::NtcFault::TsHot);

    auto vbusStat = _activeFrame.vbusStat;
    auto chrgStat = _activeFrame.chrgStat;
    bool pgStat = _activeFrame.pgStat;

    if (enHiz || !_activeFrame.vbusGd)
    {
        vbusStat = app::bq25892::VbusStat::NoInput;
        chrgStat = app::bq25892::ChrgStat::NotCharging;
        pgStat = false;
    }
    else if (!chgEnabled || ntcBlocksCharge)
    {
        if (chrgStat != app::bq25892::ChrgStat::ChargeTerminationDone)
        {
            chrgStat = app::bq25892::ChrgStat::NotCharging;
        }
    }

    _regs[0x0B] = static_cast<uint8_t>(
        ((static_cast<uint8_t>(vbusStat) & 0x07U) << 5U) |
        ((static_cast<uint8_t>(chrgStat) & 0x03U) << 3U) |
        ((pgStat ? 1U : 0U) << 2U) |
        (_activeFrame.vsysStat ? 1U : 0U)
    );

    const uint16_t effectiveIdpmMa = std::min(_activeFrame.idpmLimMa, decodeIinlimMa(_regs[0x00]));
    const uint8_t idpmCode = static_cast<uint8_t>(
        ((std::clamp<uint16_t>(effectiveIdpmMa, 100U, 3250U) - 100U + 25U) / 50U) & 0x3FU
    );

    _regs[0x13] = static_cast<uint8_t>(
        ((_activeFrame.vdpmStat ? 1U : 0U) << 7U) |
        ((_activeFrame.idpmStat ? 1U : 0U) << 6U) |
        idpmCode
    );

    _regs[0x14] = static_cast<uint8_t>(((_activeFrame.icoOptimized ? 1U : 0U) << 6U) | kReg14Default);
}

void Win32PowerSupply::latchAdcRegistersLocked()
{
    const bool enHiz = (_regs[0x00] & 0x80U) != 0U;
    const bool chgEnabled = (_regs[0x03] & 0x10U) != 0U && decodeIchgMaxMa(_regs[0x04]) > 0U;
    const auto chrgStat = static_cast<app::bq25892::ChrgStat>((_regs[0x0B] >> 3U) & 0x03U);
    const bool isCharging = !enHiz && chgEnabled && _activeFrame.vbusGd &&
                            (chrgStat == app::bq25892::ChrgStat::PreCharge ||
                             chrgStat == app::bq25892::ChrgStat::FastCharging);

    uint16_t effectiveIchgMa = 0;
    if (isCharging)
    {
        effectiveIchgMa = (chrgStat == app::bq25892::ChrgStat::FastCharging)
                              ? std::min(_activeFrame.ichgMa, decodeIchgMaxMa(_regs[0x04]))
                              : _activeFrame.ichgMa;
    }

    const uint8_t batv = encodeAdcStep(_activeFrame.vbatMv, 2304U, 20U, 4844U);
    _regs[0x0E] = static_cast<uint8_t>(((_activeFrame.thermStat ? 1U : 0U) << 7U) | batv);
    _regs[0x0F] = encodeAdcStep(_activeFrame.vsysMv, 2304U, 20U, 4844U);
    _regs[0x10] = encodeTsPercent(_activeFrame.tsPercent);

    if (_activeFrame.vbusGd || _activeFrame.vbusStat == app::bq25892::VbusStat::Otg)
    {
        const uint8_t vbusv = encodeAdcStep(_activeFrame.vbusMv, 2600U, 100U, 15300U);
        _regs[0x11] = static_cast<uint8_t>(((_activeFrame.vbusGd ? 1U : 0U) << 7U) | vbusv);
    }
    else
    {
        _regs[0x11] = 0x00U; // Table 7: VBUS ADC is NA in Battery Only Mode
    }

    _regs[0x12] = encodeAdcStep(effectiveIchgMa, 0U, 50U, 6350U);
}

void Win32PowerSupply::serviceTimersLocked(uint64_t nowMs)
{
    const uint32_t watchdogMs = watchdogTimeoutMsLocked();
    if (_hostMode && watchdogMs > 0U && (nowMs - _lastWatchdogFeedMs) >= watchdogMs)
    {
        _hostMode = false;
        _liveFaults |= kFaultMaskWatchdog;
        _latchedFaults |= kFaultMaskWatchdog;
        resetConfigDefaultsLocked(false);
        updateDerivedStatusLocked();
    }

    const bool continuousMode = (_regs[0x02] & 0x40U) != 0U;
    if (continuousMode)
    {
        _regs[0x02] |= 0x80U;
        if ((nowMs - _lastContinuousAdcMs) >= kContinuousAdcPeriodMs)
        {
            _lastContinuousAdcMs = nowMs;
            latchAdcRegistersLocked();
        }
        return;
    }

    if (_oneShotPending && (nowMs - _oneShotStartMs) >= kOneShotAdcDelayMs)
    {
        _oneShotPending = false;
        _regs[0x02] &= static_cast<uint8_t>(~0x80U);
        latchAdcRegistersLocked();
    }
}

uint32_t Win32PowerSupply::watchdogTimeoutMsLocked() const
{
    switch ((_regs[0x07] >> 4U) & 0x03U)
    {
        case 0b01: return 40000U;
        case 0b10: return 80000U;
        case 0b11: return 160000U;
        default:   return 0U;
    }
}

} // namespace platform::win32
