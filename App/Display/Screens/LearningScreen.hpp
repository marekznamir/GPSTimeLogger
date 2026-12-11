#pragma once

#include "IScreen.hpp"

namespace Display {

class LearningScreen : public IScreen<LearningScreen> {
private:

public:
    LearningScreen();

    void draw();

    void handleButton(app::port::input::Button button);
};

}