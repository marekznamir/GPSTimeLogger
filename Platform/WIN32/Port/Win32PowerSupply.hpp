#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <vector>

#include "FreeRTOS.h"
#include "PowerSupply/bq25892Utility.hpp"
#include "Rtos/StaticTask.hpp"

namespace platform::win32
{

/// High-level physical/status frame used to drive the virtual bq25892 on Win32.
struct Bq25892TestFrame {
    uint16_t vbatMv{3950};
    uint16_t vsysMv{3950};
    uint16_t vbusMv{0};
    uint16_t ichgMa{0};
    float tsPercent{50.0f};
    app::bq25892::VbusStat vbusStat{app::bq25892::VbusStat::NoInput};
    app::bq25892::ChrgStat chrgStat{app::bq25892::ChrgStat::NotCharging};
    bool pgStat{false};
    bool vsysStat{false};
    bool vbusGd{false};
    bool thermStat{false};
    bool vdpmStat{false};
    bool idpmStat{false};
    uint16_t idpmLimMa{3250};
    bool icoOptimized{false};
    app::bq25892::ChrgFault chrgFault{app::bq25892::ChrgFault::Normal};
    app::bq25892::NtcFault ntcFault{app::bq25892::NtcFault::Normal};
    bool batFault{false};
    bool boostFault{false};
};

/// Win32 software model of the TI bq25892 I2C charger (registers 0x00..0x14).
class Win32PowerSupply {
public:
    static constexpr uint8_t kI2cAddress = app::bq25892::bq25892I2cAddress;
    static constexpr std::size_t kRegisterCount = 0x15; // REG00..REG14
    static constexpr uint32_t kDefaultStepPeriodMs = 2000;
    static constexpr uint32_t kChargerIntNotifyBit = 0x01U;

    using InterruptCallback = std::function<void()>;

    static Win32PowerSupply& instance();

    /// Finds a FreeRTOS task handle by name (matching up to configMAX_TASK_NAME_LEN - 1 chars).
    static TaskHandle_t findTaskHandleByName(const char* taskName);

    /// Sends a task notification on UX_INDEX_TO_WAIT_ON__PS_TASK to power_supply_task.
    static bool notifyPowerSupplyTask(uint32_t notifyBits = kChargerIntNotifyBit);

    /// Starts optional replay task that cycles through loaded or built-in test frames.
    bool start(bool enableReplayTask = true);

    /// Resets the virtual bq25892 to Power-On-Reset defaults (Default Mode, watchdog expired).
    void reset();

    /// Emulates an I2C register block read (rejects multi-read across REG0C).
    bool readRegisters(uint8_t devAddr7, uint8_t regAddr, uint8_t* data, std::size_t len);

    /// Emulates a single-byte I2C register write and handles Host Mode / self-clearing bits.
    bool writeRegister(uint8_t devAddr7, uint8_t regAddr, uint8_t value);

    void setInterruptCallback(InterruptCallback callback);

    /// Injects a physical/status test frame immediately into the virtual charger state.
    void pushTestFrame(const Bq25892TestFrame& frame);

    /// Injects a raw 21-byte REG00..REG14 snapshot (e.g. captured from real hardware).
    void pushRawRegisterDump(const std::array<uint8_t, kRegisterCount>& dump);

    /// Loads 21-byte raw frames from Platform/WIN32/data (or exe/data); falls back to built-in scenario.
    bool loadFramesFromFile(const wchar_t* fileName = L"bq25892_frames.bin");

    void setStepPeriodMs(uint32_t periodMs);
    void setReplayPaused(bool paused);
    void triggerScenarioStep(std::size_t stepIndex);

    /// Advances internal ADC one-shot/continuous conversion and watchdog timers.
    void serviceTimers();

    std::array<uint8_t, kRegisterCount> snapshotRegisters() const;

private:
    static constexpr const char* kTaskName = "win32_bq25892_sim";
    static constexpr UBaseType_t kTaskPriority = 22;
    static constexpr std::size_t kTaskStackWords = 512;
    static constexpr uint64_t kOneShotAdcDelayMs = 20;
    static constexpr uint64_t kContinuousAdcPeriodMs = 1000;

    Win32PowerSupply();
    Win32PowerSupply(const Win32PowerSupply&) = delete;
    Win32PowerSupply& operator=(const Win32PowerSupply&) = delete;

    static void taskEntry(void* arg);
    [[noreturn]] void run();

    void resetConfigDefaultsLocked(bool fullReset);
    bool applyTestFrameLocked(const Bq25892TestFrame& frame, bool notifyOnChange, uint64_t nowMs);
    void applyRawReplayFrameLocked(std::size_t index);
    void updateDerivedStatusLocked();
    void latchAdcRegistersLocked();
    void serviceTimersLocked(uint64_t nowMs);
    uint32_t watchdogTimeoutMsLocked() const;

    mutable std::mutex _mutex{};
    std::array<uint8_t, kRegisterCount> _regs{};
    Bq25892TestFrame _activeFrame{};
    std::vector<std::array<uint8_t, kRegisterCount>> _rawReplayFrames{};
    std::size_t _replayIndex{0};
    uint32_t _stepPeriodMs{kDefaultStepPeriodMs};
    bool _replayPaused{false};

    bool _hostMode{false};
    bool _intSuppressedByFault{false};
    uint8_t _latchedFaults{0}; // REG0C bits [7:3]
    uint8_t _liveFaults{0};    // REG0C bits [7:3]
    uint8_t _liveNtcFault{0};  // REG0C bits [2:0]

    bool _oneShotPending{false};
    uint64_t _oneShotStartMs{0};
    uint64_t _lastContinuousAdcMs{0};
    uint64_t _lastWatchdogFeedMs{0};

    InterruptCallback _interruptCallback{};
    app::StaticTask<kTaskStackWords> _task{};
};

} // namespace platform::win32
