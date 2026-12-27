#include "Tasks/PowerSupplyTask.hpp"
#include "Rtos/StaticQueue.hpp"
#include "PowerSupply/bq25892.hpp"
#include <cstdint>

namespace app
{

bool PowerSupplyTask::start(AppQueues& queues)
{
    _queues = &queues;

    return _task.start(kName, kPriority, taskEntry, this);
}

void PowerSupplyTask::taskEntry(void* arg)
{
    static_cast<PowerSupplyTask*>(arg)->run();
}

void PowerSupplyTask::run()
{
    uint32_t flag;

    for(;;)
    {
        xTaskNotifyWaitIndexed(UX_INDEX_TO_WAIT_ON__PS_TASK, 0, UINT32_MAX, &flag, portMAX_DELAY);

        switch(flag)
        {
            case 0x00:
                bq25892::handleInterrupt();
                break;
            case 0x01:
                break;
        }
    }
}


}

