#include "TrackSessionTask.hpp"
#include "AppEvents.hpp"
#include "Common/EventStructures.hpp"
#include "TrackSession/TrackSession.hpp"

namespace app
{

bool TrackSessionTask::start(AppQueues& queues)
{
    _queues = &queues;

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
            switch(msg.type)
            {
                case TrackSessionEventType::GpsData:
                    trackSession.processData(msg.data.gps);
                    break;
                case TrackSessionEventType::StartSession:
                    trackSession.start();
                    break;
            }
        }
    }
}

} // namespace app