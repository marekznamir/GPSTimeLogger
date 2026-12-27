#pragma once

#include "AppQueues.hpp"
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

    static void taskEntry(void* arg);
    [[noreturn]] void run();

public:
    bool start(AppQueues& queues);  
};

} // namespace app
