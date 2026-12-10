#include "Display/Screens/MainScreen.hpp"
#include "u8g2.h"

namespace Display
{

extern u8g2_t u8g2;

void MainScreen::draw()
{
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetDrawColor(&u8g2, 1);
    u8g2_DrawFrame(&u8g2, 0, 0, 240, 160);
    u8g2_SetFont(&u8g2, u8g2_font_t0_16_tr);
    u8g2_DrawStr(&u8g2, 16, 32, "GPSTimeLogger");
    u8g2_SetFont(&u8g2, u8g2_font_6x12_tr);
    u8g2_DrawStr(&u8g2, 16, 54, "UC1698 240x160 Ready");
    u8g2_SendBuffer(&u8g2);
}

} // namespace Display
