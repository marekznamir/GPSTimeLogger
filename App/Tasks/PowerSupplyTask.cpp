#include "Tasks/PowerSupplyTask.hpp"
#include "PowerSupply/bq25892.hpp"

#include <cstdint>

namespace app
{

namespace
{

constexpr uint32_t kChargerIntBit = 0x01U;
constexpr TickType_t kPollPeriodTicks = pdMS_TO_TICKS(1000);

} // namespace

bool PowerSupplyTask::start(AppQueues& queues, StaticMutex<bq25892::DeviceState>& bqStateMutex)
{
    _queues = &queues;
    _bqStateMutex = &bqStateMutex;

    return _task.start(kName, kPriority, taskEntry, this);
}

void PowerSupplyTask::taskEntry(void* arg)
{
    static_cast<PowerSupplyTask*>(arg)->run();
}

void PowerSupplyTask::run()
{
    auto refreshBqState = [this]() {
        if (_bqStateMutex == nullptr)
        {
            return;
        }
        if (auto state = _bqStateMutex->lock())
        {
            bq25892::handleInterrupt(state.resource());
        }
    };

    bq25892::init();
    refreshBqState();

    uint32_t flags = 0;
    for (;;)
    {
        const BaseType_t notified =
            xTaskNotifyWaitIndexed(UX_INDEX_TO_WAIT_ON__PS_TASK, 0, UINT32_MAX, &flags, kPollPeriodTicks);

        if (notified == pdFALSE || (flags & kChargerIntBit) != 0U)
        {
            refreshBqState();
        }
    }
}

} // namespace app
