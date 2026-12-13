#pragma once

#include "Display/Screens/IScreen.hpp"
#include "Interface/InputPort.hpp"
#include "u8g2.h"
#include "mui.h"
#include "mui_u8g2.h"

#include <cstdint>
#include <optional>

namespace Display
{

class MainScreen : public IScreen<MainScreen> {
private:
    mui_t _ui{};
    uint8_t _brightness{50};
    mui_u8g2_u8_min_max_step_struct _brightnessCfg;
    muif_t muifList[9];

    std::optional<ScreenId> _pendingScreen{};
    /*
        Implemented only in case of wanting to change screen,
    */

    static uint8_t onLearnNewTrack(mui_t* ui, uint8_t msg);
    static uint8_t onChooseTrack(mui_t* ui, uint8_t msg);

public:
    MainScreen();

    void draw();
    std::optional<ScreenId> handleButton(app::port::input::Button button);
};

} // namespace Display
