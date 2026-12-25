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
    //u8g2_DrawStr(&u8g2, 10, 18, "Learn new track");

    const auto& cordsVec = laps.ref;

    if(cordsVec.empty())
    {
        u8g2_DrawStr(&u8g2, 30, 30, "Waiting for GPS Data...");
    }

    int32_t xMax{};
    int32_t yMax{};
    int32_t xMin{};
    int32_t yMin{};
    
    for(const auto& cords : cordsVec)
    {
        cords._x > xMax ? xMax = cords._x : (cords._x < xMin ? xMin = cords._x : 0);
        cords._y > yMax ? yMax = cords._y : (cords._y < yMin ? yMin = cords._y : 0);
    }

    for(std::size_t i{}; i < cordsVec.size() - 1; i++)
    {
        if(cordsVec.size() < 2) { return; }

        int32_t x1 = ((cordsVec[i]._x - xMin) * static_cast<int32_t>(u8g2_GetDisplayWidth(&u8g2) - 20 - 1)) / (xMax - xMin);
        int32_t y1 = ((cordsVec[i]._y - yMin) * static_cast<int32_t>(u8g2_GetDisplayHeight(&u8g2) - 20 - 1)) / (yMax - yMin);

        int32_t x2 = ((cordsVec[i + 1]._x - xMin) * static_cast<int32_t>(u8g2_GetDisplayWidth(&u8g2) - 20 - 1)) / (xMax - xMin);
        int32_t y2 = ((cordsVec[i + 1]._y - yMin) * static_cast<int32_t>(u8g2_GetDisplayHeight(&u8g2) - 20 - 1)) / (yMax - yMin);
    

        u8g2_DrawLine(&u8g2, x1 + 10, y1 + 10, x2 + 10, y2 + 10);
    }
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