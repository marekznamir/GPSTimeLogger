#include "Tasks/GpsTask.hpp"
#include "AppEvents.hpp"
#include "Ubx/UbxUtility.hpp"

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
    uint8_t gpsData[256];

    for (;;)
    {
        uint8_t payloadBuf[256];
        auto messageSize = _staticStreamBufferGps.receive(gpsData, sizeof(gpsData), pdMS_TO_TICKS(100));
        if (messageSize > 0 && ubx::recieveUbxNavPvt(gpsData, payloadBuf) == 0)
        {
            const auto* payload = reinterpret_cast<ubx::UBX_NAV_PVT*>(payloadBuf);
            _queues->trackSesssionQueue.send(makeTrackSessionGpsEvent(payload), 0);
        }
    }
}

} // namespace app
