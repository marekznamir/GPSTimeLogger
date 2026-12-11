#pragma once

#include <variant>
#include "Display/Screens/MainScreen.hpp"
#include "Interface/InputPort.hpp"
#include "Screens/LearningScreen.hpp"

namespace Display
{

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
    void handleButton(app::port::input::Button button);
};

} // namespace Display
