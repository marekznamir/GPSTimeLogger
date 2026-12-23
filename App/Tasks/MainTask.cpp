#include "Tasks/MainTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "Display/DisplayController.hpp"

namespace app
{

bool MainTask::start(AppQueues& queues, StaticMutex<app::Laps>& lapsMutex)
{
    _queues = &queues;
    _lapsMutex = &lapsMutex;

    return _task.start(kName, kPriority, taskEntry, this);
}

void MainTask::taskEntry(void* arg)
{
    static_cast<MainTask*>(arg)->run();
}

void MainTask::run()
{
    auto drawAndRender = [this]() {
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
        else
        {
            _displayController.draw();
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
