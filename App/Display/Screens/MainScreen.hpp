#pragma once

#include "Display/Screens/IScreen.hpp"

namespace Display
{

class MainScreen : public IScreen<MainScreen> {
private:

public:
    MainScreen() = default;

    void draw();
};

} // namespace Display
