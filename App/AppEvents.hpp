#pragma once

#include <cstdint>
#include "AppQueues.hpp"
#include "Display/Screens/IScreen.hpp"
#include "Interface/InputPort.hpp"
#include "Ubx/UbxMessages.hpp"
#include "Common/EventStructures.hpp"

namespace app
{

enum class AppEventType {
    NullEvent,
    ButtonPressed,
    ChangeScreenRequested
};

constexpr QueueItem64 makeButtonEvent(port::input::Button button)
{
    return (static_cast<uint64_t>(AppEventType::ButtonPressed) << 56) |
           static_cast<uint64_t>(button);
}

constexpr QueueItem64 makeChangeScreenEvent(Display::ScreenId screen)
{
    return (static_cast<uint64_t>(AppEventType::ChangeScreenRequested) << 56) |
           static_cast<uint64_t>(screen);
}

constexpr AppEventType getAppEventType(QueueItem64 item)
{
    return static_cast<AppEventType>((item >> 56) & 0xFFU);
}

constexpr port::input::Button getButtonFromEvent(QueueItem64 item)
{
    return static_cast<port::input::Button>(item & 0xFFU);
}

constexpr Display::ScreenId getScreenFromEvent(QueueItem64 item)
{
    return static_cast<Display::ScreenId>(item & 0xFFU);
}

inline TrackSessionEvent makeTrackSessionGpsEvent(const ubx::UBX_NAV_PVT* payload)
{
    if (payload == nullptr)
    {
        return TrackSessionEvent{};
    }

    GpsEvent gpsEvent{
            .iTOW = payload->pvt.iTOW,
            .year = payload->pvt.year,
            .month = payload->pvt.month,
            .day = payload->pvt.day,
            .hour = payload->pvt.hour,
            .min = payload->pvt.min,
            .sec = payload->pvt.sec,
            .lat = payload->pvt.lat,
            .lon = payload->pvt.lon,
            .height = payload->pvt.height,
            .velN = payload->pvt.velN,
            .velE = payload->pvt.velE,
            .gSpeed = payload->pvt.gSpeed,
            .headMot = payload->pvt.headMot,
            .hAcc = payload->pvt.hAcc,
            .vAcc = payload->pvt.vAcc,
            .sAcc = payload->pvt.sAcc,
            .headAcc = payload->pvt.headAcc,
            .pDOP = payload->pvt.pDOP,
            .fixType = payload->pvt.fixType,
            .numSV = payload->pvt.numSV,
            .fixValid = (payload->pvt.gnssFixOK != 0U) && (payload->pvt.invalidLlh == 0U),
            .dateTimeValid = (payload->pvt.validDate != 0U) && (payload->pvt.validTime != 0U),
        };

    return TrackSessionEvent {
        .type = TrackSessionEventType::GpsData,
        .data = gpsEvent
    };
}

} // namespace app
