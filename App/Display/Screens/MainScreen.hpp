#pragma once

#include "Display/Screens/IScreen.hpp"
#include "Interface/InputPort.hpp"
#include "u8g2.h"
#include "mui.h"
#include "mui_u8g2.h"

#include <cstdint>

namespace Display
{

class MainScreen : public IScreen<MainScreen> {
private:
    mui_t _ui{};
    uint8_t _brightness{50};
    mui_u8g2_u8_min_max_step_struct _brightnessCfg;
    muif_t muifList[9];
public:
    MainScreen();

    void draw();
    void handleButton(app::port::input::Button button);

    static uint8_t onLearnNewTrack(mui_t* ui, uint8_t msg);
    uint8_t onChooseTrack(mui_t* ui, uint8_t msg);
};

} // namespace Display
