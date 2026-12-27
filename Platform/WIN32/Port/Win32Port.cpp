#include <cstddef>
#include <cstdint>

#include "Interface/DisplayPort.hpp"
#include "Interface/InputPort.hpp"
#include "Interface/GpsPort.hpp"
#include "Interface/PowerSupplyPort.hpp"

#include "Port/Win32Display.hpp"
#include "Port/Win32Gps.hpp"
#include "Port/Win32PowerSupply.hpp"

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

namespace app::port::powersupply
{

bool readRegisters(uint8_t devAddr7, uint8_t regAddr, uint8_t* data, std::size_t len)
{
    return platform::win32::Win32PowerSupply::instance().readRegisters(devAddr7, regAddr, data, len);
}

bool writeRegister(uint8_t devAddr7, uint8_t regAddr, uint8_t value)
{
    return platform::win32::Win32PowerSupply::instance().writeRegister(devAddr7, regAddr, value);
}

} // namespace app::port::powersupply
