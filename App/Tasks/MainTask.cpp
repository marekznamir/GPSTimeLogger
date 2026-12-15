#include "Tasks/MainTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "Display/DisplayController.hpp"

namespace app
{

bool MainTask::start(AppQueues& queues)
{
    _queues = &queues;
    return _task.start(kName, kPriority, taskEntry, this);
}

void MainTask::taskEntry(void* arg)
{
    static_cast<MainTask*>(arg)->run();
}

void MainTask::run()
{
    _displayController.init();
    _displayController.draw();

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

        _displayController.draw();
    }
}

} // namespace app
