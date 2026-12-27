#pragma once

#include "Common/Cords.hpp"
#include "Display/Screens/IScreen.hpp"

#include <cstdint>
#include <optional>

namespace Display
{

class DeltaScreen : public IScreen<DeltaScreen> {
public:
    static constexpr bool NEEDS_SESSION_TELEMETRY = true;

    DeltaScreen();

    void draw(const int32_t& deltaMs, const uint32_t& currentLapTimeMs, const uint32_t& velMmS, const uint16_t& lapCount);

    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

} // namespace Display
