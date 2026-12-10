#include "Tasks/MainTask.hpp"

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

    QueueItem msg{};
    for (;;)
    {
        if (_queues != nullptr && _queues->appQueue.receive(msg, pdMS_TO_TICKS(50)))
        {
            (void)msg;
            // TODO: handle application events
        }

        _displayController.draw();
    }
}

} // namespace app
