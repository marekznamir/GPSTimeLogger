#include "TrackSessionTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "TrackSession/TrackSession.hpp"

namespace app
{

bool TrackSessionTask::start(AppQueues& queues,
                             StaticMutex<app::Laps>& lapsMutex,
                             StaticMutex<delta::SessionTelemetry>& telemetryMutex)
{
    _queues = &queues;
    _lapsMutex = &lapsMutex;
    _telemetryMutex = &telemetryMutex;

    return _task.start(kName, kPriority, taskEntry, this);
}

void TrackSessionTask::taskEntry(void* arg)
{
    static_cast<TrackSessionTask*>(arg)->run();
}

void TrackSessionTask::run()
{
    TrackSessionEvent msg{};
    
    for (;;)
    {
        if (_queues != nullptr && _queues->trackSesssionQueue.receive(msg, pdMS_TO_TICKS(50)))
        {
            delta::SessionAction sessionAction = delta::SessionAction::None;
            delta::SessionTelemetry telemetrySnapshot{};
            bool hasTelemetry = false;

            if (_lapsMutex != nullptr)
            {
                if (auto laps = _lapsMutex->lock())
                {
                    switch (msg.type)
                    {
                        case TrackSessionEventType::GpsData:
                            sessionAction = trackSession.processData(msg.data.gps, laps.resource());
                            break;
                        case TrackSessionEventType::StartSession:
                            trackSession.start(laps.resource());
                            break;
                    }
                    telemetrySnapshot = trackSession.telemetry();
                    hasTelemetry = true;
                }
            }

            if (hasTelemetry && _telemetryMutex != nullptr)
            {
                if (auto telemetry = _telemetryMutex->lock())
                {
                    telemetry.resource() = telemetrySnapshot;
                }
            }

            switch (sessionAction)
            {
                case delta::SessionAction::None:
                    break;
                case delta::SessionAction::LearningFinished:
                    _queues->appQueue.send(makeChangeScreenEvent(Display::ScreenId::DeltaScreen));
                    break;
            }
        }
    }
}

} // namespace app