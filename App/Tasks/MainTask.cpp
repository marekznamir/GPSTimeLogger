#include "Tasks/MainTask.hpp"
#include "AppEvents.hpp"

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
            _displayController.handleButton(getButtonFromEvent(item));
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
