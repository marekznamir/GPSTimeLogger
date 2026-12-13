#include "App.hpp"
#include "Interface/DisplayPort.hpp"
#include "Interface/GpsPort.hpp"
#include "Interface/InputPort.hpp"

namespace app::port::display
{

uint8_t u8x8_byte_4wire_hw_spi(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr)
{
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    // TODO: implement STM32 SPI transport for UC1698
    return 1;
}

uint8_t u8x8_gpio_and_delay_stm32(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr)
{
    (void)u8x8;
    (void)msg;
    (void)arg_int;
    (void)arg_ptr;
    // TODO: implement STM32 GPIO/delay callbacks for UC1698
    return 1;
}

void render(const uint8_t* buffer, std::size_t sizeBytes)
{
    (void)buffer;
    (void)sizeBytes;
    // TODO: flush display buffer over SPI DMA if needed outside u8g2 callbacks
}

} // namespace app::port::display

namespace app::port::input
{

bool pollButton(Button& outButton)
{
    (void)outButton;
    // TODO: scan STM32 3x2 keypad matrix
    return false;
}

} // namespace app::port::input

namespace app::port::gps
{

bool init(GpsStreamBuffer& streamBuffer)
{
    (void)streamBuffer;
    // TODO: start HAL_UARTEx_ReceiveToIdle_DMA(&huart1, ...) and hook ISR to streamBuffer.sendFromIsr
    return true;
}

} // namespace app::port::gps
