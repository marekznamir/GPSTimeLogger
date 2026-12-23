#pragma once

#include "AppQueues.hpp"
#include "Display/DisplayController.hpp"
#include "Rtos/StaticTask.hpp"
#include "Common/Cords.hpp"
#include "Rtos/StaticMutex.hpp"

namespace app
{

class MainTask {
private:
    static constexpr const char* kName = "main_task";
    static constexpr UBaseType_t kPriority = 24;
    static constexpr std::size_t kStackWords = 2048;

    StaticTask<kStackWords> _task{};
    AppQueues* _queues{ nullptr };
    Display::DisplayController _displayController;
    StaticMutex<app::Laps>* _lapsMutex{ nullptr };

    static void taskEntry(void* arg);
    [[noreturn]] void run();

public:
    bool start(AppQueues& queues, StaticMutex<app::Laps>& lapsMutex);

    
};

} // namespace app
