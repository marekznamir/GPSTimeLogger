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
    QueueItem msg{};
    for (;;)
    {
        if (_queues != nullptr && _queues->appQueue.receive(msg, pdMS_TO_TICKS(100)))
        {
            (void)msg;
            // TODO: handle application events
        }
    }
}

} // namespace app
