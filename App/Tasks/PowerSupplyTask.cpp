#include "Tasks/PowerSupplyTask.hpp"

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
   
}


}

