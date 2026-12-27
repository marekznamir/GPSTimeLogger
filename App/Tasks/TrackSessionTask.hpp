#pragma once

#include "AppQueues.hpp"
#include "Common/Cords.hpp"
#include "Rtos/StaticMutex.hpp"
#include "Rtos/StaticTask.hpp"
#include "TrackSession/TrackSession.hpp"

namespace app
{

class TrackSessionTask {
private:
    static constexpr const char* kName = "track_session_task";
    static constexpr UBaseType_t kPriority = 24;
    static constexpr std::size_t kStackWords = 1024;

    StaticTask<kStackWords> _task{};
    AppQueues* _queues{ nullptr };
    StaticMutex<app::Laps>* _lapsMutex{ nullptr };
    StaticMutex<delta::SessionTelemetry>* _telemetryMutex{ nullptr };

    delta::TrackSession trackSession;

    static void taskEntry(void* arg);
    void run();

public:
    bool start(AppQueues& queues,
               StaticMutex<app::Laps>& lapsMutex,
               StaticMutex<delta::SessionTelemetry>& telemetryMutex);
};

} // namespace app
