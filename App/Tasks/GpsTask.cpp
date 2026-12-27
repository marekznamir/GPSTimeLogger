#include "Tasks/GpsTask.hpp"
#include "AppEvents.hpp"
#include "Ubx/UbxUtility.hpp"

#include <cstring>

namespace app
{

namespace
{

void updateDateTimeFromPvt(DateTime& dt, const ubx::UBX_NAV_PVT::PVT& pvt)
{
    dt.dateValid = (pvt.validDate != 0U);
    dt.timeValid = (pvt.validTime != 0U);
    dt.valid = dt.dateValid && dt.timeValid;

    if (dt.dateValid)
    {
        dt.year = pvt.year;
        dt.month = pvt.month;
        dt.day = pvt.day;
    }

    if (dt.timeValid)
    {
        dt.hour = pvt.hour;
        dt.min = pvt.min;
        dt.sec = pvt.sec;
    }
}

} // namespace

bool GpsTask::start(AppQueues& queues, StaticMutex<DateTime>& dateTimeMutex)
{
    _queues = &queues;
    _dateTimeMutex = &dateTimeMutex;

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
            ubx::UBX_NAV_PVT payload{};
            std::memcpy(payload.data, payloadBuf, sizeof(payload.data));

            if (_dateTimeMutex != nullptr)
            {
                if (auto dateTime = _dateTimeMutex->lock())
                {
                    updateDateTimeFromPvt(dateTime.resource(), payload.pvt);
                }
            }

            if (_queues != nullptr)
            {
                _queues->trackSesssionQueue.send(makeTrackSessionGpsEvent(&payload), 0);
            }
        }
    }
}

} // namespace app
