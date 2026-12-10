#include "Display/DisplayController.hpp"
#include "Interface/DisplayPort.hpp"
#include "u8g2.h"

#include <utility>

namespace Display
{

u8g2_t u8g2;

template<typename Screen, typename... Args>
void DisplayController::set_screen(Args&&... args)
{
    currentScreen.emplace<Screen>(std::forward<Args>(args)...);
}

void DisplayController::init()
{
    set_screen<MainScreen>();

    u8g2_Setup_uc1698_240x160_f(
        &u8g2,
        U8G2_R0,
        app::port::display::u8x8_byte_4wire_hw_spi,
        app::port::display::u8x8_gpio_and_delay_stm32
    );

    u8g2_InitDisplay(&u8g2);
    u8g2_SetPowerSave(&u8g2, 0);
    u8g2_SetContrast(&u8g2, 50);
    u8g2_ClearBuffer(&u8g2);
}

void DisplayController::draw()
{
    std::visit([](auto&& screen) {
        screen.draw();
    }, currentScreen);

    app::port::display::render(
        u8g2_GetBufferPtr(&u8g2),
        app::port::display::kBufferSizeBytes
    );
}

} // namespace Display
