#include "Tasks/SdCardTask.hpp"

namespace app
{

bool SdCardTask::start(AppQueues& queues)
{
    _queues = &queues;
    return _task.start(kName, kPriority, taskEntry, this);
}

void SdCardTask::taskEntry(void* arg)
{
    static_cast<SdCardTask*>(arg)->run();
}

void SdCardTask::run()
{
    QueueItem64 msg{};
    for (;;)
    {
        if (_queues != nullptr && _queues->sdCardQueue.receive(msg, pdMS_TO_TICKS(500)))
        {
            (void)msg;
            // TODO: handle SD card logging request
        }
    }
}

} // namespace app
