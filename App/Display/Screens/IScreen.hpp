#pragma once

#include <cstddef>
#include <cstdint>
#include "Interface/InputPort.hpp"

namespace Display
{

enum class ScreenId
{
    Main,
    Learning,
    ChooseTrack,
};

template <typename T>
class IScreen {
public:
    IScreen() = default;
    void draw();
    void handleButton(app::port::input::Button button);
};

} // namespace Display
