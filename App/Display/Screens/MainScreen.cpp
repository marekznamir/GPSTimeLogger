#include "Display/Screens/MainScreen.hpp"
#include "mui.h"
#include "u8g2.h"
#include <cstdint>
#include <utility>

namespace Display
{

constexpr fds_t kFds[] =
    MUI_FORM(1)
    MUI_STYLE(0)
    MUI_LABEL(10, 18, "GPSTimeLogger")
    MUI_XY("HL", 0, 26)
    MUI_STYLE(1)
    MUI_XYT("CT", 10, 40, "Choose track")
    MUI_XYT("LT", 10, 56, "Learn new track")
    MUI_GOTO(10, 72, 2, "Settings")

    MUI_FORM(2)
    MUI_STYLE(0)
    MUI_LABEL(10, 22, "Settings")
    MUI_XY("HL", 0, 28)
    MUI_STYLE(1)
    MUI_LABEL(10, 56, "Brightness:")
    MUI_XY("BR", 10, 78)
    MUI_STYLE(0)
    MUI_XYT("BK", 120, 136, "Back")
;

extern u8g2_t u8g2;

MainScreen::MainScreen()
    : _brightnessCfg{&_brightness, 0, 100, 10, MUI_MMS_SHOW_VALUE | MUI_MMS_NO_WRAP, 160}
    , muifList{
        MUIF_U8G2_FONT_STYLE(0, u8g2_font_t0_16_tr),
        MUIF_U8G2_FONT_STYLE(1, u8g2_font_6x12_tr),
        MUIF_U8G2_LABEL(),
        MUIF_RO("HL", mui_hline),
        MUIF_GOTO(mui_u8g2_btn_goto_w1_pi),
        MUIF("BR", MUIF_CFLAG_IS_CURSOR_SELECTABLE, &_brightnessCfg, mui_u8g2_u8_fixed_width_bar_wm_mse_pf),
        MUIF_BUTTON("BK", mui_u8g2_btn_back_wm_fi),
        MUIF("LT", MUIF_CFLAG_IS_CURSOR_SELECTABLE, this, &MainScreen::onLearnNewTrack),
        MUIF("CT", MUIF_CFLAG_IS_CURSOR_SELECTABLE, this, &MainScreen::onChooseTrack)
    }
{
    mui_Init(&_ui, &u8g2, kFds, muifList, sizeof(muifList) / sizeof(muifList[0]));
    mui_GotoForm(&_ui, 1, 0);
}

void MainScreen::draw()
{
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetDrawColor(&u8g2, 1);
    u8g2_SetFontMode(&u8g2, 1);
    u8g2_SetBitmapMode(&u8g2, 1);
    mui_Draw(&_ui);

    u8g2_SendBuffer(&u8g2);
}

std::optional<ScreenId> MainScreen::handleButton(app::port::input::Button button)
{
    using app::port::input::Button;

    switch (button)
    {
        case Button::UP:
            if (_ui.is_mud)
            {
                mui_NextField(&_ui);
            }
            else
            {
                mui_PrevField(&_ui);
            }
            break;
        case Button::DOWN:
            if (_ui.is_mud)
            {
                mui_PrevField(&_ui);
            }
            else
            {
                mui_NextField(&_ui);
            }
            break;
        case Button::OK:
            mui_SendSelect(&_ui);
            break;
        case Button::BACK:
            if (_ui.is_mud)
            {
                mui_SendSelect(&_ui);
            }
            else
            {
                mui_RestoreForm(&_ui);
            }
            break;
        case Button::VIEW:
        case Button::FN:
            break;
    }

    return std::exchange(_pendingScreen, std::nullopt);
}

uint8_t MainScreen::onLearnNewTrack(mui_t* ui, uint8_t msg)
{
    switch (msg)
    {
        case MUIF_MSG_DRAW:
            mui_u8g2_draw_button_pi(ui, 120, 4, ui->text); // mandatory to draw it in menu
            break;
        case MUIF_MSG_CURSOR_SELECT:
        {
            auto* self = static_cast<MainScreen*>(muif_get_data(ui->uif));
            self->_pendingScreen = ScreenId::LearningScreen;
            break;
        }
    }
    return 0;
}

uint8_t MainScreen::onChooseTrack(mui_t* ui, uint8_t msg)
{
    switch (msg)
    {
        case MUIF_MSG_DRAW:
            mui_u8g2_draw_button_pi(ui, 120, 4, ui->text);
            break;
        case MUIF_MSG_CURSOR_SELECT:
        {
            auto* self = static_cast<MainScreen*>(muif_get_data(ui->uif));
            self->_pendingScreen = ScreenId::ChooseTrackScreen;
            break;
        }
    }
    return 0;
}

} // namespace Display
