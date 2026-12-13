#include "Port/Win32Gps.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <utility>

#include "task.h"

namespace platform::win32
{

namespace
{

namespace fs = std::filesystem;

constexpr wchar_t kLapDataFileName[] =
    L"2026-11-08_22-23-59_ks_red_bull_ring-ks_red_bull_ring_bmw_m3_e92_full_ubx.ubx";

fs::path getExecutableDirectory()
{
    std::array<wchar_t, MAX_PATH> modulePath{};
    const DWORD length = GetModuleFileNameW(nullptr, modulePath.data(), static_cast<DWORD>(modulePath.size()));
    if (length == 0 || length >= modulePath.size())
    {
        return {};
    }
    return fs::path(modulePath.data()).parent_path();
}

fs::path findLapDataFile()
{
    const fs::path exeDir = getExecutableDirectory();
    const fs::path cwd = fs::current_path();

    const std::array<fs::path, 3> candidates = {
        exeDir.empty() ? fs::path{} : (exeDir / L"data" / kLapDataFileName),
        cwd / L"Platform" / L"WIN32" / L"data" / kLapDataFileName,
        cwd / L"data" / kLapDataFileName,
    };

    for (const auto& candidate : candidates)
    {
        std::error_code ec{};
        if (!candidate.empty() && fs::is_regular_file(candidate, ec))
        {
            return candidate;
        }
    }
    return {};
}

} // namespace

UbxFramesStreamer& UbxFramesStreamer::instance()
{
    static UbxFramesStreamer inst;
    return inst;
}

void UbxFramesStreamer::setSendCallback(SendCallback callback)
{
    _sendCallback = std::move(callback);
}

bool UbxFramesStreamer::start()
{
    if (_task.handle() != nullptr)
    {
        return true;
    }

    if (!_sendCallback)
    {
        return false;
    }

    if (!loadTestDataFromFile())
    {
        std::cerr << "[Win32Gps] Continuing without UBX replay frames." << std::endl;
        return true;
    }

    return _task.start(kTaskName, kTaskPriority, taskEntry, this);
}

void UbxFramesStreamer::taskEntry(void* arg)
{
    static_cast<UbxFramesStreamer*>(arg)->run();
}

void UbxFramesStreamer::run()
{
    const std::size_t frameCount = _frames.size() / kUbxNavPvtFrameBytes;
    if (frameCount == 0)
    {
        vTaskDelete(nullptr);
        return;
    }

    std::size_t frameIndex = 0;
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        const uint8_t* frame = &_frames[frameIndex * kUbxNavPvtFrameBytes];
        const std::size_t sent = _sendCallback(frame, kUbxNavPvtFrameBytes, portMAX_DELAY);
        if (sent == kUbxNavPvtFrameBytes)
        {
            frameIndex = (frameIndex + 17) % frameCount;
        }

        vTaskDelayUntil(&lastWakeTime, kFramePeriodTicks);
    }
}

bool UbxFramesStreamer::loadTestDataFromFile()
{
    const fs::path path = findLapDataFile();
    if (path.empty())
    {
        std::cerr << "[Win32Gps] Lap data file not found in exe/data or Platform/WIN32/data." << std::endl;
        return false;
    }

    std::error_code ec{};
    const auto fileSize = fs::file_size(path, ec);
    if (ec || fileSize < kUbxNavPvtFrameBytes)
    {
        std::cerr << "[Win32Gps] Invalid lap data file size: " << path.string() << std::endl;
        return false;
    }

    const auto remainder = fileSize % kUbxNavPvtFrameBytes;
    if (remainder != 0)
    {
        std::cerr << "[Win32Gps] Warning: file size not divisible by " << kUbxNavPvtFrameBytes
                  << " bytes; trailing " << remainder << " bytes ignored." << std::endl;
    }

    const std::size_t usableBytes = static_cast<std::size_t>(fileSize - remainder);
    _frames.resize(usableBytes);

    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        std::cerr << "[Win32Gps] Error opening file: " << path.string() << std::endl;
        _frames.clear();
        return false;
    }

    if (!file.read(reinterpret_cast<char*>(_frames.data()), static_cast<std::streamsize>(usableBytes)))
    {
        std::cerr << "[Win32Gps] Error reading file: " << path.string() << std::endl;
        _frames.clear();
        return false;
    }

    if (_frames[0] != 0xB5U || _frames[1] != 0x62U)
    {
        std::cerr << "[Win32Gps] Unexpected UBX sync header in: " << path.string() << std::endl;
        _frames.clear();
        return false;
    }

    return true;
}

} // namespace platform::win32
