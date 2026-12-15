#pragma once

#include <cstdint>
#include "Rtos/StaticQueue.hpp"
#include "Common/EventStructures.hpp"

namespace app
{

using QueueItem64 = uint64_t;

struct AppQueues
{
    static constexpr std::size_t kAppQueueLen = 32;
    static constexpr std::size_t kSdCardQueueLen = 16;
    static constexpr std::size_t kTrackSesssionQueueLen = 4;

    StaticQueue<QueueItem64, kAppQueueLen> appQueue{};
    StaticQueue<QueueItem64, kSdCardQueueLen> sdCardQueue{};
    StaticQueue<TrackSessionEvent, kTrackSesssionQueueLen> trackSesssionQueue{};

    bool init()
    {
        return appQueue.init("app_queue") &&
            sdCardQueue.init("sd_card_queue") &&
            trackSesssionQueue.init("track_session_queue");
    }
};

} // namespace app
