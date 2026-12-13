#pragma once

#include "Display/Screens/IScreen.hpp"

namespace Display {

class LearningScreen : public IScreen<LearningScreen> {
private:

public:
    LearningScreen();

    void draw();

    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

}