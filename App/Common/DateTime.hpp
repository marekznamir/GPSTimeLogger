#pragma once

#include <cstdint>

namespace app
{

struct DateTime {
    uint16_t year{0};
    uint8_t month{0};
    uint8_t day{0};
    uint8_t hour{0};
    uint8_t min{0};
    uint8_t sec{0};

    bool dateValid{false};
    bool timeValid{false};
    bool valid{false};

    void timeAsString(char* destinationTime) const; // "HH:MM:SS" + '\0' (min 9 B)
    void dateAsString(char* destinationDate) const; // "DD.MM.YYYY" + '\0' (min 11 B)
};

DateTime& dateTimeStorage();

} // namespace app
