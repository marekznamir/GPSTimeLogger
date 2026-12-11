#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "Interface/DisplayPort.hpp"
#include "Interface/InputPort.hpp"

namespace platform::win32
{

class Win32Display {
public:
    static constexpr int kScale = 3;
    static constexpr int kLcdWidth = static_cast<int>(app::port::display::kWidth);
    static constexpr int kLcdHeight = static_cast<int>(app::port::display::kHeight);
    static constexpr int kScaledWidth = kLcdWidth * kScale;
    static constexpr int kScaledHeight = kLcdHeight * kScale;

    static Win32Display& instance();

    bool createWindow();
    int runMessageLoop();
    void shutdown();

    void publishFrame(const uint8_t* buffer, std::size_t sizeBytes);
    bool popButton(app::port::input::Button& outButton);

private:
    static constexpr UINT kMsgFrameReady = WM_APP + 1;
    static constexpr uint8_t kSlotIndexMask = 0x03U;
    static constexpr uint8_t kDirtyFlag = 0x04U;
    static constexpr std::size_t kButtonQueueCapacity = 32;
    static constexpr int kButtonBaseId = 1000;

    struct FrameSlot {
        std::array<uint8_t, app::port::display::kBufferSizeBytes> pixels{};
    };

    Win32Display() = default;
    ~Win32Display();
    Win32Display(const Win32Display&) = delete;
    Win32Display& operator=(const Win32Display&) = delete;

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    void onCreate(HWND hwnd);
    void onPaint(HWND hwnd);
    void onButtonTriggered(app::port::input::Button button);
    void pushButton(app::port::input::Button button);
    bool consumeLatestFrame();
    void decodeFrameToBgra(const std::array<uint8_t, app::port::display::kBufferSizeBytes>& src);
    void updateStatusLabel(app::port::input::Button button);

    std::atomic<HWND> _hwnd{nullptr};
    HWND _statusLabel{nullptr};
    HFONT _uiFont{nullptr};
    HBRUSH _bgBrush{nullptr};
    RECT _lcdRect{};

    std::array<FrameSlot, 3> _slots{};
    std::array<uint8_t, app::port::display::kBufferSizeBytes> _lastPublished{};
    bool _hasPublishedFrame{false};
    std::size_t _writeIdx{0};
    std::size_t _readIdx{1};
    std::atomic<uint8_t> _sharedState{2};

    std::array<uint32_t, app::port::display::kWidth * app::port::display::kHeight> _rgbaBuffer{};

    std::array<app::port::input::Button, kButtonQueueCapacity> _buttonQueue{};
    std::atomic<std::size_t> _btnHead{0};
    std::atomic<std::size_t> _btnTail{0};
};

} // namespace platform::win32
