#include "TrackSessionTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "TrackSession/TrackSession.hpp"

namespace app
{

bool TrackSessionTask::start(AppQueues& queues, StaticMutex<app::Laps>& lapsMutex)
{
    _queues = &queues;
    _lapsMutex = &lapsMutex;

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
            if (_lapsMutex != nullptr)
            {
                if (auto laps = _lapsMutex->lock())
                {
                    switch (msg.type)
                    {
                        case TrackSessionEventType::GpsData:
                            trackSession.processData(msg.data.gps, laps.resource());
                            break;
                        case TrackSessionEventType::StartSession:
                            trackSession.start(laps.resource());
                            break;
                    }
                }
            }
        }
    }
}

} // namespace app