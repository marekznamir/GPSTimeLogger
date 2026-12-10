#pragma once

#include <cstddef>
#include <cstdint>
#include "u8g2.h"

namespace app::port::display
{

inline constexpr std::size_t kWidth = 240;
inline constexpr std::size_t kHeight = 160;
inline constexpr std::size_t kBufferSizeBytes = (kWidth * kHeight) / 8;

uint8_t u8x8_byte_4wire_hw_spi(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr);
uint8_t u8x8_gpio_and_delay_stm32(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr);

void render(const uint8_t* buffer, std::size_t sizeBytes);

} // namespace app::port::display
