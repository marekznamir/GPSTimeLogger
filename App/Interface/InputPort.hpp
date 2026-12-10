#pragma once

#include <cstdint>

namespace app::port::input
{

enum class Button {
    UP = 0,
    DOWN = 1,
    OK = 2,
    BACK = 3,
    VIEW = 4,
    FN = 5
};

bool pollButton(Button& outButton);

} // namespace app::port::input
