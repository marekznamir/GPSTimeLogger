#include "App.hpp"
#include "Interface/DisplayPort.hpp"
#include "Interface/GpsPort.hpp"
#include "Interface/InputPort.hpp"
#include "Interface/PowerSupplyPort.hpp"
#include "i2c.h"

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

namespace app::port::powersupply
{

namespace
{

constexpr uint32_t kI2cTimeoutMs = 20;

} // namespace

bool readRegisters(uint8_t devAddr7, uint8_t regAddr, uint8_t* data, std::size_t len)
{
    if (data == nullptr || len == 0)
    {
        return false;
    }

    return HAL_I2C_Mem_Read(
        &hi2c1,
        static_cast<uint16_t>(devAddr7 << 1U),
        regAddr,
        I2C_MEMADD_SIZE_8BIT,
        data,
        static_cast<uint16_t>(len),
        kI2cTimeoutMs
    ) == HAL_OK;
}

bool writeRegister(uint8_t devAddr7, uint8_t regAddr, uint8_t value)
{
    return HAL_I2C_Mem_Write(
        &hi2c1,
        static_cast<uint16_t>(devAddr7 << 1U),
        regAddr,
        I2C_MEMADD_SIZE_8BIT,
        &value,
        1U,
        kI2cTimeoutMs
    ) == HAL_OK;
}

} // namespace app::port::powersupply
