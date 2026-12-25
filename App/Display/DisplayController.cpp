#include "Display/DisplayController.hpp"
#include "Interface/DisplayPort.hpp"
#include "Screens/IScreen.hpp"
#include "Screens/LearningScreen.hpp"
#include "u8g2.h"

#include <type_traits>
#include <utility>

namespace Display
{

u8g2_t u8g2;

template<typename Screen, typename... Args>
void DisplayController::setScreen(Args&&... args)
{
    currentScreen.emplace<Screen>(std::forward<Args>(args)...);
}

void DisplayController::switchScreen(ScreenId screen)
{
    switch (screen)
    {
        case ScreenId::MainScreen:
            if (!std::holds_alternative<MainScreen>(currentScreen))
            {
                setScreen<MainScreen>();
            }
            break;
        case ScreenId::LearningScreen:
            setScreen<LearningScreen>();
            break;
        case ScreenId::ChooseTrackScreen:
            break;
    }
}

void DisplayController::init()
{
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

    setScreen<MainScreen>();
}

bool DisplayController::needsLapsData() const
{
    return std::visit([](const auto& screen) {
        return std::remove_reference_t<decltype(screen)>::NEEDS_LAPS_DATA;
    }, currentScreen);
}

void DisplayController::draw()
{
    std::visit([](auto&& screen) {
        if constexpr (!std::remove_reference_t<decltype(screen)>::NEEDS_LAPS_DATA)
        {
            screen.draw();
        }
    }, currentScreen);
}

void DisplayController::draw(const app::Laps& laps)
{
    std::visit([&laps](auto&& screen) {
        if constexpr (std::remove_reference_t<decltype(screen)>::NEEDS_LAPS_DATA)
        {
            screen.draw(laps);
        }
        else
        {
            screen.draw();
        }
    }, currentScreen);
}

void DisplayController::render()
{
    u8g2_SendBuffer(&u8g2);
    app::port::display::render(
        u8g2_GetBufferPtr(&u8g2),
        app::port::display::kBufferSizeBytes
    );
}

UiAction DisplayController::handleButton(app::port::input::Button button)
{
    auto next = std::visit([button](auto&& screen) {
        return screen.handleButton(button);
    }, currentScreen);

    /*
    If next != std::nullopt we call switchScreen()
    */
    if (!next)
    {
        return UiAction::None;
    }

    switchScreen(*next);

    if (*next == ScreenId::LearningScreen)
    {
        return UiAction::StartLearningSession;
    }

    return UiAction::None;
}

} // namespace Display
