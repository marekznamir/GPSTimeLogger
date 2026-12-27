#include "Display/Screens/DeltaScreen.hpp"
#include "u8g2.h"

namespace Display
{

extern u8g2_t u8g2;

DeltaScreen::DeltaScreen() = default;

void DeltaScreen::draw(const int32_t& deltaMs, const uint32_t& currentLapTimeMs, const uint32_t& velMmS, const uint16_t& lapCount)
{
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetDrawColor(&u8g2, 1);
    u8g2_SetFontMode(&u8g2, 1);
}

std::optional<ScreenId> DeltaScreen::handleButton(app::port::input::Button button)
{
    using app::port::input::Button;

    if (button == Button::BACK)
    {
        return ScreenId::MainScreen;
    }

    return std::nullopt;
}

} // namespace Display
