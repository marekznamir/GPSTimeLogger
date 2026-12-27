#pragma once

#include "Common/Cords.hpp"
#include "Display/Screens/MainScreen.hpp"
#include "Interface/InputPort.hpp"
#include "Screens/IScreen.hpp"
#include "Common/DateTime.hpp"
#include "Screens/LearningScreen.hpp"

#include <cstdint>
#include <variant>
#include <optional>

namespace Display
{

enum class UiAction {
    None,
    StartLearningSession,
};

class DisplayController {
private:
    std::variant<MainScreen, LearningScreen> currentScreen;

    template<typename Screen, typename... Args>
    void setScreen(Args&&... args);
public:
    DisplayController() = default;
    ~DisplayController() = default;

    void init();
    bool needsLapsData() const;
    void draw();
    void draw(const app::Laps& laps);
    void drawEssentials(const bool& isCharging, const uint8_t& batLevel, const app::DateTime& dateTime);
    void render();
    UiAction handleButton(app::port::input::Button button);
    void switchScreen(ScreenId screen);
};

} // namespace Display
