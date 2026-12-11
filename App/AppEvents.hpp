#pragma once

#include <cstdint>
#include "AppQueues.hpp"
#include "Interface/InputPort.hpp"

namespace app
{

enum class AppEventType {
    NullEvent = 0x00,
    ButtonPressed = 0x01,
};

constexpr QueueItem makeButtonEvent(port::input::Button button)
{
    return (static_cast<uint64_t>(AppEventType::ButtonPressed) << 56) |
           static_cast<uint64_t>(button);
}

constexpr AppEventType getAppEventType(QueueItem item)
{
    return static_cast<AppEventType>((item >> 56) & 0xFFU);
}

constexpr port::input::Button getButtonFromEvent(QueueItem item)
{
    return static_cast<port::input::Button>(item & 0xFFU);
}

} // namespace app
