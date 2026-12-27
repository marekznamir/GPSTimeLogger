#pragma once

#include <cstddef>
#include <cstdint>

namespace app::port::powersupply
{
    bool readRegisters(uint8_t devAddr7, uint8_t regAddr, uint8_t* data, std::size_t len);

    bool writeRegister(uint8_t devAddr7, uint8_t regAddr, uint8_t value);
}