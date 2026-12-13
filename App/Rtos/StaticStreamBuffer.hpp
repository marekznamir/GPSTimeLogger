#pragma once

#include <cstddef>
#include <cstdint>
#include "FreeRTOS.h"
#include "stream_buffer.h"

namespace app
{

template <std::size_t BufferSizeBytes, std::size_t TriggerLevelBytes = 1>
class StaticStreamBuffer {
private:
    uint8_t _storage[BufferSizeBytes]{};
    StaticStreamBuffer_t _controlBlock{};
    StreamBufferHandle_t _handle{ nullptr };

public:
    bool init()
    {
        if (_handle != nullptr)
        {
            return true;
        }

        _handle = xStreamBufferCreateStatic(BufferSizeBytes, TriggerLevelBytes, _storage, &_controlBlock);
        
        return _handle != nullptr;
    }

    std::size_t send(const void* txData, std::size_t dataLengthBytes, TickType_t ticksToWait = 0)
    {
        if (_handle == nullptr || txData == nullptr || dataLengthBytes == 0)
        {
            return 0;
        }

        return xStreamBufferSend(_handle, txData, dataLengthBytes, ticksToWait);
    }

    std::size_t sendFromIsr(const void* txData, std::size_t dataLengthBytes, BaseType_t* higherPriorityTaskWoken)
    {
        if (_handle == nullptr || txData == nullptr || dataLengthBytes == 0)
        {
            return 0;
        }

        return xStreamBufferSendFromISR(_handle, txData, dataLengthBytes, higherPriorityTaskWoken);
    }

    std::size_t receive(void* rxData, std::size_t bufferLengthBytes, TickType_t ticksToWait)
    {
        if (_handle == nullptr || rxData == nullptr || bufferLengthBytes == 0)
        {
            return 0;
        }

        return xStreamBufferReceive(_handle, rxData, bufferLengthBytes, ticksToWait);
    }

    std::size_t spacesAvailable() const
    {
        return _handle != nullptr ? xStreamBufferSpacesAvailable(_handle) : 0;
    }

    StreamBufferHandle_t handle() const { return _handle; }

    static constexpr std::size_t bufferSize() { return BufferSizeBytes; }
};

} // namespace app