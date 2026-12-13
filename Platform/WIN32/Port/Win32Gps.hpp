#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "FreeRTOS.h"
#include "Rtos/StaticTask.hpp"

namespace platform::win32
{

class UbxFramesStreamer {
public:
    static constexpr std::size_t kUbxNavPvtFrameBytes = 100;
    static constexpr TickType_t kFramePeriodTicks = pdMS_TO_TICKS(100);

    using SendCallback = std::function<std::size_t(const void*, std::size_t, TickType_t)>;

    static UbxFramesStreamer& instance();

    void setSendCallback(SendCallback callback);
    bool start();

private:
    static constexpr const char* kTaskName = "win32_gps_sim";
    static constexpr UBaseType_t kTaskPriority = 22;
    static constexpr std::size_t kTaskStackWords = 512;

    UbxFramesStreamer() = default;
    UbxFramesStreamer(const UbxFramesStreamer&) = delete;
    UbxFramesStreamer& operator=(const UbxFramesStreamer&) = delete;

    static void taskEntry(void* arg);
    void run();
    bool loadTestDataFromFile();

    SendCallback _sendCallback{};
    std::vector<uint8_t> _frames{};
    app::StaticTask<kTaskStackWords> _task{};
};

} // namespace platform::win32
