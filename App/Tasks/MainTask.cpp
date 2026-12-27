#include "Tasks/MainTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "Display/DisplayController.hpp"
#include "PowerSupply/bq25892Utility.hpp"

#include <array>
#include <cstdint>

namespace app
{

namespace
{

struct BatteryThreshold {
    uint16_t riseMv;
    uint16_t fallMv;
};

constexpr std::array<BatteryThreshold, 3> kBatteryThresholds{{
    { 3700U, 3640U }, // 0 <-> 1
    { 3880U, 3820U }, // 1 <-> 2
    { 4060U, 4000U }, // 2 <-> 3
}};

constexpr uint8_t kMaxBatteryLevel = static_cast<uint8_t>(kBatteryThresholds.size());

bool isBatteryCharging(const bq25892::DeviceState& state)
{
    return state.valid &&
           (state.chrgStat == bq25892::ChrgStat::PreCharge ||
            state.chrgStat == bq25892::ChrgStat::FastCharging);
}

uint8_t computeBatteryLevel(const bq25892::DeviceState& state, uint8_t prevLevel, bool hasPrevLevel)
{
    if (!state.valid || state.lowBattery)
    {
        return 0U;
    }

    if (state.chrgStat == bq25892::ChrgStat::ChargeTerminationDone)
    {
        return kMaxBatteryLevel;
    }

    uint8_t level = hasPrevLevel ? prevLevel : 0U;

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

} // namespace

bool MainTask::start(AppQueues& queues,
                     StaticMutex<app::Laps>& lapsMutex,
                     StaticMutex<bq25892::DeviceState>& bqStateMutex,
                     StaticMutex<DateTime>& dateTimeMutex,
                     StaticMutex<delta::SessionTelemetry>& telemetryMutex)
{
    _queues = &queues;
    _lapsMutex = &lapsMutex;
    _bqStateMutex = &bqStateMutex;
    _dateTimeMutex = &dateTimeMutex;
    _telemetryMutex = &telemetryMutex;

    return _task.start(kName, kPriority, taskEntry, this);
}

void MainTask::taskEntry(void* arg)
{
    static_cast<MainTask*>(arg)->run();
}

void MainTask::run()
{
    uint8_t vbatLevel{0};
    bool hasBatteryLevel{false};

    auto drawAndRender = [this, &vbatLevel, &hasBatteryLevel]() {
        bool isCharging{false};
        if (_bqStateMutex != nullptr)
        {
            if (auto bqState = _bqStateMutex->lock())
            {
                const bq25892::DeviceState state = bqState.resource();
                isCharging = isBatteryCharging(state);
                if (state.valid)
                {
                    vbatLevel = computeBatteryLevel(state, vbatLevel, hasBatteryLevel);
                    hasBatteryLevel = true;
                }
            }
        }

        if (_displayController.needsLapsData())
        {
            if (_lapsMutex != nullptr)
            {
                if (auto laps = _lapsMutex->lock())
                {
                    _displayController.draw(laps.resource());
                }
            }
        }
        else if (_displayController.needsSessionTelemetry())
        {
            if (_telemetryMutex != nullptr)
            {
                if (auto telemetry = _telemetryMutex->lock())
                {
                    _displayController.draw(telemetry.resource());
                }
            }
        }
        else
        {
            _displayController.draw();
        }

        if (_dateTimeMutex != nullptr)
        {
            if (auto dateTime = _dateTimeMutex->lock())
            {
                _displayController.drawEssentials(isCharging, vbatLevel, dateTime.resource());
            }
        }

        _displayController.render();
    };

    _displayController.init();
    drawAndRender();

    auto handleEvent = [this](QueueItem64 item) {
        if (getAppEventType(item) == AppEventType::ButtonPressed)
        {
            auto uiAction = _displayController.handleButton(getButtonFromEvent(item));

            switch(uiAction)
            {
                case Display::UiAction::StartLearningSession:
                {
                    TrackSessionEvent msg{};
                    msg.type = TrackSessionEventType::StartSession;
                    _queues->trackSesssionQueue.send(msg);
                    break;
                }
                case Display::UiAction::None:
                    break;
            }
        }
        else if(getAppEventType(item) == AppEventType::ChangeScreenRequested)
        {
            _displayController.switchScreen(getScreenFromEvent(item));
            /* TODO:
            Handle ChangeScreenRequested
            Inform mainTask on state changed in trackSession and vice versa
            Change screen from TrackSessionTask and vice versas
            */
        
        }
    };

    QueueItem64 msg{};
    for (;;)
    {
        if (_queues != nullptr && _queues->appQueue.receive(msg, pdMS_TO_TICKS(50)))
        {
            handleEvent(msg);
            while (_queues->appQueue.receive(msg, 0))
            {
                handleEvent(msg);
            }
        }

        drawAndRender();
    }
}

} // namespace app
