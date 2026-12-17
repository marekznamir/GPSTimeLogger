#pragma once

#include "FreeRTOS.h"
#include "semphr.h"

namespace app
{

template<typename T>
class StaticMutex;

class Guard {
private:
    StaticMutex& _mutex;
    bool _locked;

public:
    Guard(StaticMutex& mutex, TickType_t ticksToWait) : _mutex(mutex)
    {
        _locked = (_mutex._handle != nullptr && xSemaphoreTake(_mutex._handle, ticksToWait) == pdTRUE);
    }

    ~Guard()
    {
        if(_locked)
        {
            xSemaphoreGive(_mutex._handle);
        }
    }

    operator bool() const { return _locked; }
    T* operator->() const { return &_mutex._resource; }
    T& operator*() const { return _mutex._resource; }
};


template <typename T>
class StaticMutex {
private:
    T& _resource;
    StaticSemaphore_t _controlBlock{};
    SemaphoreHandle_t _handle{ nullptr };

public:
    StaticMutex(T& resource) : _resource(resource) {}

    bool init()
    {
        if (_handle != nullptr)
        {
            return true;
        }
        _handle = xSemaphoreCreateMutexStatic(&_controlBlock);
        
        return _handle != nullptr;
    }

    Guard lock(TickType_t ticksToWait = portMAX_DELAY)
    {
        return Guard(*this, ticksToWait);
    }
};

} // namespace app
