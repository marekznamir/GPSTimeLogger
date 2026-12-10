#include "Tasks/GpsTask.hpp"

namespace app
{

bool GpsTask::start(AppQueues& queues)
{
    _queues = &queues;
    return _task.start(kName, kPriority, taskEntry, this);
}

void GpsTask::taskEntry(void* arg)
{
    static_cast<GpsTask*>(arg)->run();
}

void GpsTask::run()
{
    (void)_queues;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

} // namespace app
