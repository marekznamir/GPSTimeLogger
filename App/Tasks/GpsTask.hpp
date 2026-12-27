#pragma once

#include "AppQueues.hpp"
#include "Common/DateTime.hpp"
#include "Interface/GpsPort.hpp"
#include "Rtos/StaticMutex.hpp"
#include "Rtos/StaticTask.hpp"

namespace app
{

class GpsTask {
private:
    static constexpr const char* kName = "gps_task";
    static constexpr UBaseType_t kPriority = 23;
    static constexpr std::size_t kStackWords = 1024;

    StaticTask<kStackWords> _task{};
    AppQueues* _queues{nullptr};
    StaticMutex<DateTime>* _dateTimeMutex{nullptr};
    StaticStreamBuffer<256, 1> _staticStreamBufferGps{};

    static void taskEntry(void* arg);
    void run();

public:
    bool start(AppQueues& queues, StaticMutex<DateTime>& dateTimeMutex);
};

} // namespace app
