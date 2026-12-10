#include "Tasks/KeybLedsTask.hpp"

namespace app
{

bool KeybLedsTask::start(AppQueues& queues)
{
    _queues = &queues;
    return _task.start(kName, kPriority, taskEntry, this);
}

void KeybLedsTask::taskEntry(void* arg)
{
    static_cast<KeybLedsTask*>(arg)->run();
}

void KeybLedsTask::run()
{
    (void)_queues;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

} // namespace app
