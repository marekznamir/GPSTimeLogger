#include "Port/Win32Display.hpp"

#include <algorithm>
#include <cstring>

namespace platform::win32
{

namespace
{

constexpr wchar_t kWindowClassName[] = L"GPSTimeLoggerWin32Display";
constexpr wchar_t kWindowTitle[] = L"GPSTimeLogger Display Emulator (UC1698 240x160)";

constexpr int kPadding = 12;
constexpr int kPanelGap = 12;
constexpr int kPanelWidth = 132;
constexpr int kStatusHeight = 22;
constexpr int kStatusGap = 8;
constexpr int kButtonGap = 6;

constexpr uint32_t kColorPixelOn = 0x000F172A;   // dark ink
constexpr uint32_t kColorPixelOff = 0x00E6EEF5;  // light FSTN backlight
constexpr COLORREF kColorBg = RGB(43, 43, 43);
constexpr COLORREF kColorStatusText = RGB(220, 226, 232);

struct ButtonSpec {
    app::port::input::Button id;
    const wchar_t* name;
    const wchar_t* label;
};

constexpr ButtonSpec kButtons[] = {
    {app::port::input::Button::UP,   L"UP",   L"Up\n(Up / W)"},
    {app::port::input::Button::DOWN, L"DOWN", L"Down\n(Down / S)"},
    {app::port::input::Button::OK,   L"OK",   L"OK\n(Enter / Space)"},
    {app::port::input::Button::BACK, L"BACK", L"Back\n(Esc / Bksp)"},
    {app::port::input::Button::VIEW, L"VIEW", L"View\n(V)"},
    {app::port::input::Button::FN,   L"FN",   L"Fn\n(F)"},
};

const wchar_t* buttonName(app::port::input::Button btn)
{
    for (const auto& spec : kButtons)
    {
        if (spec.id == btn)
        {
            return spec.name;
        }
    }
    return L"?";
}

bool mapKeyToButton(WPARAM key, app::port::input::Button& outButton)
{
    switch (key)
    {
        case VK_UP:
        case 'W':
            outButton = app::port::input::Button::UP;
            return true;
        case VK_DOWN:
        case 'S':
            outButton = app::port::input::Button::DOWN;
            return true;
        case VK_RETURN:
        case VK_SPACE:
            outButton = app::port::input::Button::OK;
            return true;
        case VK_ESCAPE:
        case VK_BACK:
            outButton = app::port::input::Button::BACK;
            return true;
        case 'V':
            outButton = app::port::input::Button::VIEW;
            return true;
        case 'F':
            outButton = app::port::input::Button::FN;
            return true;
        default:
            return false;
    }
}

} // namespace

Win32Display& Win32Display::instance()
{
    static Win32Display display;
    return display;
}

Win32Display::~Win32Display()
{
    if (_uiFont != nullptr)
    {
        DeleteObject(_uiFont);
        _uiFont = nullptr;
    }
    if (_bgBrush != nullptr)
    {
        DeleteObject(_bgBrush);
        _bgBrush = nullptr;
    }
}

bool Win32Display::createWindow()
{
    const HINSTANCE hInstance = GetModuleHandleW(nullptr);

    if (_bgBrush == nullptr)
    {
        _bgBrush = CreateSolidBrush(kColorBg);
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &Win32Display::wndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
    wc.hbrBackground = _bgBrush;
    wc.lpszClassName = kWindowClassName;

    if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    {
        return false;
    }

    _lcdRect = RECT{
        kPadding,
        kPadding,
        kPadding + kScaledWidth,
        kPadding + kScaledHeight
    };

    const int clientWidth = kPadding + kScaledWidth + kPanelGap + kPanelWidth + kPadding;
    const int clientHeight = kPadding + kScaledHeight + kStatusGap + kStatusHeight + kPadding;

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT windowRect{0, 0, clientWidth, clientHeight};
    AdjustWindowRectEx(&windowRect, style, FALSE, 0);

    _rgbaBuffer.fill(kColorPixelOff);

    const HWND hwnd = CreateWindowExW(
        0,
        kWindowClassName,
        kWindowTitle,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    if (hwnd == nullptr)
    {
        return false;
    }

    _hwnd.store(hwnd, std::memory_order_release);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return true;
}

int Win32Display::runMessageLoop()
{
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN)
        {
            const bool isRepeat = (msg.lParam & (static_cast<LPARAM>(1) << 30)) != 0;
            app::port::input::Button button{};
            if (!isRepeat && mapKeyToButton(msg.wParam, button))
            {
                onButtonTriggered(button);
                continue;
            }
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

void Win32Display::shutdown()
{
    const HWND hwnd = _hwnd.exchange(nullptr, std::memory_order_acq_rel);
    if (hwnd != nullptr && IsWindow(hwnd))
    {
        PostMessageW(hwnd, WM_CLOSE, 0, 0);
    }
}

void Win32Display::publishFrame(const uint8_t* buffer, std::size_t sizeBytes)
{
    if (buffer == nullptr || sizeBytes == 0)
    {
        return;
    }

    const std::size_t copyBytes = std::min(sizeBytes, app::port::display::kBufferSizeBytes);
    if (_hasPublishedFrame &&
        copyBytes == app::port::display::kBufferSizeBytes &&
        std::memcmp(_lastPublished.data(), buffer, copyBytes) == 0)
    {
        return;
    }

    auto& dst = _slots[_writeIdx].pixels;
    dst.fill(0);
    std::memcpy(dst.data(), buffer, copyBytes);

    std::memcpy(_lastPublished.data(), dst.data(), app::port::display::kBufferSizeBytes);
    _hasPublishedFrame = true;

    const uint8_t prev = _sharedState.exchange(
        static_cast<uint8_t>(_writeIdx | kDirtyFlag),
        std::memory_order_acq_rel
    );
    _writeIdx = static_cast<std::size_t>(prev & kSlotIndexMask);

    const HWND hwnd = _hwnd.load(std::memory_order_acquire);
    if (hwnd != nullptr && (prev & kDirtyFlag) == 0)
    {
        PostMessageW(hwnd, kMsgFrameReady, 0, 0);
    }
}

bool Win32Display::popButton(app::port::input::Button& outButton)
{
    const std::size_t tail = _btnTail.load(std::memory_order_relaxed);
    if (tail == _btnHead.load(std::memory_order_acquire))
    {
        return false;
    }

    outButton = _buttonQueue[tail];
    _btnTail.store((tail + 1U) % kButtonQueueCapacity, std::memory_order_release);
    return true;
}

void Win32Display::pushButton(app::port::input::Button button)
{
    const std::size_t head = _btnHead.load(std::memory_order_relaxed);
    const std::size_t next = (head + 1U) % kButtonQueueCapacity;
    if (next == _btnTail.load(std::memory_order_acquire))
    {
        return;
    }

    _buttonQueue[head] = button;
    _btnHead.store(next, std::memory_order_release);
}

bool Win32Display::consumeLatestFrame()
{
    const uint8_t state = _sharedState.load(std::memory_order_acquire);
    if ((state & kDirtyFlag) == 0)
    {
        return false;
    }

    const uint8_t prev = _sharedState.exchange(
        static_cast<uint8_t>(_readIdx),
        std::memory_order_acq_rel
    );
    _readIdx = static_cast<std::size_t>(prev & kSlotIndexMask);
    return true;
}

void Win32Display::decodeFrameToBgra(const std::array<uint8_t, app::port::display::kBufferSizeBytes>& src)
{
    constexpr std::size_t kBytesPerRow = app::port::display::kWidth / 8;

    for (std::size_t y = 0; y < app::port::display::kHeight; ++y)
    {
        const std::size_t srcRowOffset = y * kBytesPerRow;
        uint32_t* dstRow = &_rgbaBuffer[y * app::port::display::kWidth];

        for (std::size_t byteIdx = 0; byteIdx < kBytesPerRow; ++byteIdx)
        {
            const uint8_t bits = src[srcRowOffset + byteIdx];
            const std::size_t xBase = byteIdx * 8U;
            for (std::size_t bit = 0; bit < 8U; ++bit)
            {
                const bool on = (bits & (0x80U >> bit)) != 0;
                dstRow[xBase + bit] = on ? kColorPixelOn : kColorPixelOff;
            }
        }
    }
}

void Win32Display::onCreate(HWND hwnd)
{
    const HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));

    _uiFont = CreateFontW(
        -13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"
    );

    const int panelX = kPadding + kScaledWidth + kPanelGap;
    const int btnCount = static_cast<int>(sizeof(kButtons) / sizeof(kButtons[0]));
    const int totalGaps = (btnCount - 1) * kButtonGap;
    const int btnHeight = (kScaledHeight - totalGaps) / btnCount;

    for (int i = 0; i < btnCount; ++i)
    {
        const int btnY = kPadding + i * (btnHeight + kButtonGap);
        const int controlId = kButtonBaseId + static_cast<int>(kButtons[i].id);
        const HWND btnHwnd = CreateWindowExW(
            0,
            L"BUTTON",
            kButtons[i].label,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_MULTILINE,
            panelX,
            btnY,
            kPanelWidth,
            btnHeight,
            hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(controlId)),
            hInstance,
            nullptr
        );
        if (btnHwnd != nullptr && _uiFont != nullptr)
        {
            SendMessageW(btnHwnd, WM_SETFONT, reinterpret_cast<WPARAM>(_uiFont), TRUE);
        }
    }

    const int statusY = kPadding + kScaledHeight + kStatusGap;
    const int statusWidth = kScaledWidth + kPanelGap + kPanelWidth;
    _statusLabel = CreateWindowExW(
        0,
        L"STATIC",
        L"Ready | 240x160 (3x)",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
        kPadding,
        statusY,
        statusWidth,
        kStatusHeight,
        hwnd,
        nullptr,
        hInstance,
        nullptr
    );
    if (_statusLabel != nullptr && _uiFont != nullptr)
    {
        SendMessageW(_statusLabel, WM_SETFONT, reinterpret_cast<WPARAM>(_uiFont), TRUE);
    }
}

void Win32Display::updateStatusLabel(app::port::input::Button button)
{
    if (_statusLabel == nullptr)
    {
        return;
    }

    wchar_t text[64]{};
    wsprintfW(text, L"Button: %s | 240x160 (3x)", buttonName(button));
    SetWindowTextW(_statusLabel, text);
}

void Win32Display::onButtonTriggered(app::port::input::Button button)
{
    pushButton(button);
    updateStatusLabel(button);
    const HWND hwnd = _hwnd.load(std::memory_order_relaxed);
    if (hwnd != nullptr)
    {
        SetFocus(hwnd);
    }
}

void Win32Display::onPaint(HWND hwnd)
{
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hwnd, &ps);

    if (consumeLatestFrame())
    {
        decodeFrameToBgra(_slots[_readIdx].pixels);
    }

    RECT bezelRect = _lcdRect;
    InflateRect(&bezelRect, 2, 2);
    const HBRUSH bezelBrush = CreateSolidBrush(RGB(17, 17, 17));
    FrameRect(hdc, &bezelRect, bezelBrush);
    InflateRect(&bezelRect, -1, -1);
    FrameRect(hdc, &bezelRect, bezelBrush);
    DeleteObject(bezelBrush);

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kLcdWidth;
    bmi.bmiHeader.biHeight = -kLcdHeight; // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetStretchBltMode(hdc, STRETCH_DELETESCANS);
    StretchDIBits(
        hdc,
        _lcdRect.left,
        _lcdRect.top,
        kScaledWidth,
        kScaledHeight,
        0,
        0,
        kLcdWidth,
        kLcdHeight,
        _rgbaBuffer.data(),
        &bmi,
        DIB_RGB_COLORS,
        SRCCOPY
    );

    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK Win32Display::wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    Win32Display* self = nullptr;
    if (msg == WM_NCCREATE)
    {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<Win32Display*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    else
    {
        self = reinterpret_cast<Win32Display*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr)
    {
        return self->handleMessage(hwnd, msg, wParam, lParam);
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT Win32Display::handleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            onCreate(hwnd);
            return 0;

        case kMsgFrameReady:
            InvalidateRect(hwnd, &_lcdRect, FALSE);
            return 0;

        case WM_PAINT:
            onPaint(hwnd);
            return 0;

        case WM_COMMAND:
            if (HIWORD(wParam) == BN_CLICKED)
            {
                const int id = LOWORD(wParam) - kButtonBaseId;
                if (id >= static_cast<int>(app::port::input::Button::UP) &&
                    id <= static_cast<int>(app::port::input::Button::FN))
                {
                    onButtonTriggered(static_cast<app::port::input::Button>(id));
                }
            }
            return 0;

        case WM_CTLCOLORSTATIC:
        {
            HDC hdcStatic = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdcStatic, kColorStatusText);
            SetBkColor(hdcStatic, kColorBg);
            return reinterpret_cast<LRESULT>(_bgBrush);
        }

        case WM_DESTROY:
            _hwnd.store(nullptr, std::memory_order_release);
            _statusLabel = nullptr;
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace platform::win32
