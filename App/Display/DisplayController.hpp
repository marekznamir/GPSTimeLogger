#pragma once

#include "Display/Screens/MainScreen.hpp"
#include "Interface/InputPort.hpp"
#include "Screens/IScreen.hpp"
#include "Screens/LearningScreen.hpp"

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
    void draw();
    UiAction handleButton(app::port::input::Button button);
    void switchScreen(ScreenId screen);
};

} // namespace Display
