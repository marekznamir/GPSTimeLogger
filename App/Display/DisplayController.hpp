#pragma once

#include "Display/Screens/MainScreen.hpp"
#include "Interface/InputPort.hpp"
#include "Screens/IScreen.hpp"
#include "Screens/LearningScreen.hpp"

#include <variant>
#include <optional>

namespace Display
{

class DisplayController {
private:
    std::variant<MainScreen, LearningScreen> currentScreen;

    template<typename Screen, typename... Args>
    void setScreen(Args&&... args);

    void switchScreen(ScreenId screen);
public:
    DisplayController() = default;
    ~DisplayController() = default;

    void init();
    void draw();
    void handleButton(app::port::input::Button button);
};

} // namespace Display
