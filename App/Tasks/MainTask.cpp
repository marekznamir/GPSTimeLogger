#include "Tasks/MainTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "Display/DisplayController.hpp"
#include "PowerSupply/bq25892.hpp"

#include <cstdint>

namespace app
{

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
                isCharging = bq25892::isBatteryCharging(state);
                if (state.valid)
                {
                    vbatLevel = bq25892::computeBatteryLevel(state, vbatLevel, hasBatteryLevel);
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
