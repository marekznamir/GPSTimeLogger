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

bool DisplayController::needsSessionTelemetry() const
{
    return std::visit([](const auto& screen) {
        return std::remove_reference_t<decltype(screen)>::NEEDS_SESSION_TELEMETRY;
    }, currentScreen);
}

void DisplayController::draw()
{
    std::visit([](auto&& screen) {
        using ScreenT = std::remove_reference_t<decltype(screen)>;
        if constexpr (!ScreenT::NEEDS_LAPS_DATA && !ScreenT::NEEDS_SESSION_TELEMETRY)
        {
            screen.draw();
        }
    }, currentScreen);
}

void DisplayController::draw(const app::Laps& laps)
{
    std::visit([&laps](auto&& screen) {
        using ScreenT = std::remove_reference_t<decltype(screen)>;
        if constexpr (ScreenT::NEEDS_LAPS_DATA && !ScreenT::NEEDS_SESSION_TELEMETRY)
        {
            screen.draw(laps);
        }
        else if constexpr (!ScreenT::NEEDS_LAPS_DATA && !ScreenT::NEEDS_SESSION_TELEMETRY)
        {
            screen.draw();
        }
    }, currentScreen);
}

void DisplayController::draw(const app::delta::SessionTelemetry& telemetry)
{
    std::visit([&telemetry](auto&& screen) {
        using ScreenT = std::remove_reference_t<decltype(screen)>;
        if constexpr (!ScreenT::NEEDS_LAPS_DATA && ScreenT::NEEDS_SESSION_TELEMETRY)
        {
            screen.draw(
                telemetry.deltaMs,
                telemetry.currentLapTimeMs,
                telemetry.velMmS,
                telemetry.lapCount
            );
        }
        else if constexpr (!ScreenT::NEEDS_LAPS_DATA && !ScreenT::NEEDS_SESSION_TELEMETRY)
        {
            screen.draw();
        }
    }, currentScreen);
}

void DisplayController::drawEssentials(const bool& isCharging, const uint8_t& batLevel, const app::DateTime& dateTime)
{
    static constexpr uint8_t image_Charging_lightning_bits[] = {0x80,0x00,0x40,0x00,0x20,0x00,0x10,0x00,0x78,0x00,0x3c,0x00,0x10,0x00,0x08,0x00,0x04,0x00,0x02,0x00};

    u8g2_DrawFrame(&u8g2, 0, 140, 240, 20);
    u8g2_DrawFrame(&u8g2, 209, 144, 27, 12);
    u8g2_DrawFrame(&u8g2, 207, 146, 3, 8);

    if(isCharging)
    {
        u8g2_DrawXBM(&u8g2, 218, 145, 9, 10, image_Charging_lightning_bits);
    }
    else if(batLevel == 3)
    {
        u8g2_DrawBox(&u8g2, 211, 146, 7, 8);
        u8g2_DrawBox(&u8g2, 219, 146, 7, 8);
        u8g2_DrawBox(&u8g2, 227, 146, 7, 8);
    }
    else if(batLevel == 2)
    {
        u8g2_DrawBox(&u8g2, 211, 146, 7, 8);
        u8g2_DrawBox(&u8g2, 219, 146, 7, 8);
    }
    else if(batLevel == 1)
    {
        u8g2_DrawBox(&u8g2, 227, 146, 7, 8);
    }

    char time[9];
    char date[11];

    dateTime.timeAsString(time);
    dateTime.dateAsString(date);

    u8g2_SetFont(&u8g2, u8g2_font_t0_16_tr);
    u8g2_DrawStr(&u8g2, 2, 154, time);
    u8g2_DrawStr(&u8g2, 90, 154, date);


    u8g2_SendBuffer(&u8g2);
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
