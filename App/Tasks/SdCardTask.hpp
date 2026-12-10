#pragma once

#include "AppQueues.hpp"
#include "Rtos/StaticTask.hpp"

namespace app
{

class SdCardTask {
private:
    static constexpr const char* kName = "sd_card_task";
    static constexpr UBaseType_t kPriority = 8;
    static constexpr std::size_t kStackWords = 2048;

    StaticTask<kStackWords> _task{};
    AppQueues* _queues{nullptr};

    static void taskEntry(void* arg);
    void run();

public:
    bool start(AppQueues& queues);
};

} // namespace app
