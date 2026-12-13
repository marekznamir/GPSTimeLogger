#include "Interface/DisplayPort.hpp"
#include "Interface/InputPort.hpp"
#include "Interface/GpsPort.hpp"

#include "Port/Win32Display.hpp"
#include "Port/Win32Gps.hpp"

namespace app::port::display
{

uint8_t u8x8_byte_4wire_hw_spi(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr)
{
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    return 1;
}

uint8_t u8x8_gpio_and_delay_stm32(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr)
{
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    return 1;
}

void render(const uint8_t* buffer, std::size_t sizeBytes)
{
    platform::win32::Win32Display::instance().publishFrame(buffer, sizeBytes);
}

} // namespace app::port::display

namespace app::port::input
{

bool pollButton(Button& outButton)
{
    return platform::win32::Win32Display::instance().popButton(outButton);
}

} // namespace app::port::input

namespace app::port::gps
{

bool init(StaticStreamBuffer<256, 1>& streamBuffer)
{
    auto& streamer = platform::win32::UbxFramesStreamer::instance();
    
    streamer.setSendCallback([&streamBuffer](const void* data, std::size_t sizeBytes, TickType_t ticksToWait) {
        return streamBuffer.send(data, sizeBytes, ticksToWait);
    });

    return streamer.start();
}

} // namespace app::port::gps
