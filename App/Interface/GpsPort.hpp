#pragma once

#include <cstddef>
#include "Rtos/StaticStreamBuffer.hpp"

namespace app::port::gps
{
    bool init(StaticStreamBuffer<256, 1>& streamBuffer);
    
} // namespace app::port::gps