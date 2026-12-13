#pragma once

#include <cstdint>
#include <optional>
#include "Interface/InputPort.hpp"

namespace Display
{

enum class ScreenId : uint8_t
{
    MainScreen,
    LearningScreen,
    ChooseTrackScreen,
};

template <typename T>
class IScreen {
public:
    IScreen() = default;
    void draw();
    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

} // namespace Display
