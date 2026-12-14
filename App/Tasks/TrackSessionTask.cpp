#include "TrackSessionTask.hpp"
#include "AppEvents.hpp"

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
    (void)_queues;

    GpsEvent msg{};
    for (;;)
    {
        if (_queues != nullptr && _queues->trackSesssionQueue.receive(msg, pdMS_TO_TICKS(50)))
        {
            
        }
    }
}

} // namespace app