#pragma once

#include <cstddef>
#include <cstdint>
#include "FreeRTOS.h"
#include "queue.h"

namespace app
{

template <typename T, std::size_t Length>
class StaticQueue {
private:
    alignas(T) uint8_t _storage[Length * sizeof(T)]{}; // critical section, so alignas is pretty much required
    StaticQueue_t _controlBlock{};
    QueueHandle_t _handle{ nullptr };

public:
    bool init(const char* registryName = nullptr)
    {
        if (_handle != nullptr)
        {
            return true;
        }
        _handle = xQueueCreateStatic(Length, sizeof(T), _storage, &_controlBlock);
        if (_handle == nullptr)
        {
            return false;
        }

        
        /*
        * The queue registry is just a means for kernel aware debuggers to locate
        * queue structures.  It has no other purpose so is an optional component.
        For prod, switch to 0.
        */

        #if (configQUEUE_REGISTRY_SIZE > 0)
        if (registryName != nullptr)
        {
            vQueueAddToRegistry(_handle, registryName);
        }
        #else
        (void)registryName;
        #endif
        return true;
    }

    bool send(const T& item, TickType_t ticksToWait = 0)
    {
        return _handle != nullptr && xQueueSend(_handle, &item, ticksToWait) == pdTRUE;
    }

    bool sendFromIsr(const T& item, BaseType_t* higherPriorityTaskWoken)
    {
        return _handle != nullptr && xQueueSendFromISR(_handle, &item, higherPriorityTaskWoken) == pdTRUE;
    }

    bool receive(T& outItem, TickType_t ticksToWait)
    {
        return _handle != nullptr && xQueueReceive(_handle, &outItem, ticksToWait) == pdTRUE;
    }

    QueueHandle_t handle() const { return _handle; }
};

} // namespace app
