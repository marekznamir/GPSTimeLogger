#include "Tasks/KeybLedsTask.hpp"
#include "AppEvents.hpp"
#include "Interface/InputPort.hpp"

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
    port::input::Button button{};
    for (;;)
    {
        while (port::input::pollButton(button))
        {
            if (_queues != nullptr)
            {
                _queues->appQueue.send(makeButtonEvent(button), 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

} // namespace app
