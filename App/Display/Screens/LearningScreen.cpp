#include "Display/Screens/LearningScreen.hpp"
#include "Common/Cords.hpp"
#include "u8g2.h"

namespace Display {

extern u8g2_t u8g2;

LearningScreen::LearningScreen()
{

}

void LearningScreen::draw(const app::Laps& laps)
{
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetDrawColor(&u8g2, 1);
    u8g2_SetFontMode(&u8g2, 1);
    u8g2_SetFont(&u8g2, u8g2_font_t0_16_tr);
    u8g2_DrawStr(&u8g2, 10, 18, "Learn new track");
}

std::optional<ScreenId> LearningScreen::handleButton(app::port::input::Button button)
{
    using app::port::input::Button;

    if (button == Button::BACK)
    {
        return ScreenId::MainScreen;
    }

    return std::nullopt;
}

} // namespace Display