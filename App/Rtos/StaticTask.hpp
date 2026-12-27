#pragma once

#include <cstddef>
#include "FreeRTOS.h"
#include "task.h"

namespace app
{

constexpr uint8_t UX_INDEX_TO_WAIT_ON__PS_TASK = 0;
template <std::size_t StackWords>
class StaticTask {
private:
    StackType_t _stack[StackWords]{};
    StaticTask_t _tcb{};
    TaskHandle_t _handle{ nullptr };

public:
    static constexpr std::size_t kStackWords = StackWords;

    bool start(const char* name, UBaseType_t priority, TaskFunction_t entry, void* arg = nullptr)
    {
        if (_handle != nullptr)
        {
            return false;
        }
        _handle = xTaskCreateStatic(entry, name, StackWords, arg, priority, _stack, &_tcb);
        return _handle != nullptr;
    }

    TaskHandle_t handle() const { return _handle; }
};

} // namespace app
