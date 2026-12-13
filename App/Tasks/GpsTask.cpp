#include "Tasks/GpsTask.hpp"

namespace app
{

bool GpsTask::start(AppQueues& queues)
{
    _queues = &queues;

    if (!_staticStreamBufferGps.init())
    {
        return false;
    }

    if (!port::gps::init(_staticStreamBufferGps))
    {
        return false;
    }

    return _task.start(kName, kPriority, taskEntry, this);
}

void GpsTask::taskEntry(void* arg)
{
    static_cast<GpsTask*>(arg)->run();
}

void GpsTask::run()
{
    (void)_queues;

    uint8_t gpsData[256];

    for (;;)
    {
        auto messageSize = _staticStreamBufferGps.receive(gpsData, sizeof(gpsData), pdMS_TO_TICKS(100));
        if (messageSize > 0)
        {
            // TODO: decode UBX-NAV-PVT frame and forward to Delta / queues
        }
    }
}

} // namespace app
