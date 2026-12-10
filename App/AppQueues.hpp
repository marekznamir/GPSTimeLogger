#pragma once

#include <cstdint>
#include "Rtos/StaticQueue.hpp"

namespace app
{

using QueueItem = uint64_t;

struct AppQueues
{
    static constexpr std::size_t kAppQueueLen = 32;
    static constexpr std::size_t kSdCardQueueLen = 16;

    StaticQueue<QueueItem, kAppQueueLen> appQueue{};
    StaticQueue<QueueItem, kSdCardQueueLen> sdCardQueue{};

    bool init()
    {
        return appQueue.init("app_queue") && sdCardQueue.init("sd_card_queue");
    }
};

} // namespace app
