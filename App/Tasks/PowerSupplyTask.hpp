#pragma once

#include "AppQueues.hpp"
#include "PowerSupply/bq25892.hpp"
#include "Rtos/StaticMutex.hpp"
#include "Rtos/StaticTask.hpp"

namespace app
{

class PowerSupplyTask {
private:
    static constexpr const char* kName = "power_supply_task";
    static constexpr UBaseType_t kPriority = 24;
    static constexpr std::size_t kStackWords = 2048;

    StaticTask<kStackWords> _task{};
    AppQueues* _queues{ nullptr };
    StaticMutex<bq25892::DeviceState>* _bqStateMutex{ nullptr };

    static void taskEntry(void* arg);
    [[noreturn]] void run();

public:
    bool start(AppQueues& queues, StaticMutex<bq25892::DeviceState>& bqStateMutex);
};

} // namespace app
