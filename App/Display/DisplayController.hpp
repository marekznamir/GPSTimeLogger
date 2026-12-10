#pragma once

#include <variant>
#include "Display/Screens/MainScreen.hpp"

namespace Display
{

class DisplayController {
private:
    std::variant<MainScreen> currentScreen;

    template<typename Screen, typename... Args>
    void set_screen(Args&&... args);

public:
    DisplayController() = default;
    ~DisplayController() = default;

    void init();
    void draw();
};

} // namespace Display
