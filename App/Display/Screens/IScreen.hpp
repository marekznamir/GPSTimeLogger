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
    static constexpr bool NEEDS_LAPS_DATA = false;
    static constexpr bool NEEDS_SESSION_TELEMETRY = false;

    IScreen() = default;
    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

} // namespace Display
