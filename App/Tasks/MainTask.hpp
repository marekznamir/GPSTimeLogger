#pragma once

#include "AppQueues.hpp"
#include "Display/DisplayController.hpp"
#include "Rtos/StaticTask.hpp"
#include "Common/Cords.hpp"
#include "Common/DateTime.hpp"
#include "PowerSupply/bq25892.hpp"
#include "Rtos/StaticMutex.hpp"
#include "TrackSession/TrackSession.hpp"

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
    StaticMutex<bq25892::DeviceState>* _bqStateMutex{ nullptr };
    StaticMutex<DateTime>* _dateTimeMutex{ nullptr };
    StaticMutex<delta::SessionTelemetry>* _telemetryMutex{ nullptr };

    static void taskEntry(void* arg);
    [[noreturn]] void run();

public:
    bool start(AppQueues& queues,
               StaticMutex<app::Laps>& lapsMutex,
               StaticMutex<bq25892::DeviceState>& bqStateMutex,
               StaticMutex<DateTime>& dateTimeMutex,
               StaticMutex<delta::SessionTelemetry>& telemetryMutex);

    
};

} // namespace app
