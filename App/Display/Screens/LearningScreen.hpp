#pragma once

#include "Common/Cords.hpp"
#include "Display/Screens/IScreen.hpp"

namespace Display 
{

class LearningScreen : public IScreen<LearningScreen> {
private:

public:
    static constexpr bool NEEDS_LAPS_DATA = true;

    LearningScreen();

    void draw(const app::Laps& laps);

    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

}