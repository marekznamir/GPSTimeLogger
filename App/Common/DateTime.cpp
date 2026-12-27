#include "Common/DateTime.hpp"

#include <charconv>

namespace app
{

char* writePadded(char* dst, uint16_t value, int width)
{
    const auto [end, ec] = std::to_chars(dst, dst + width, value);
    if (ec != std::errc{})
    {
        for (int i = 0; i < width; ++i)
        {
            dst[i] = '0';
        }
        return dst + width;
    }

    const int len = static_cast<int>(end - dst);
    const int pad = width - len;
    if (pad > 0)
    {
        for (int i = len - 1; i >= 0; --i)
        {
            dst[i + pad] = dst[i];
        }
        for (int i = 0; i < pad; ++i)
        {
            dst[i] = '0';
        }
    }

    return dst + width;
}

void DateTime::timeAsString(char* destinationTime) const
{
    if (destinationTime == nullptr)
    {
        return;
    }

    char* p = writePadded(destinationTime, hour, 2);
    *p++ = ':';
    p = writePadded(p, min, 2);
    *p++ = ':';
    p = writePadded(p, sec, 2);
    *p = '\0';
}

void DateTime::dateAsString(char* destinationDate) const
{
    if (destinationDate == nullptr)
    {
        return;
    }

    char* p = writePadded(destinationDate, day, 2);
    *p++ = '.';
    p = writePadded(p, month, 2);
    *p++ = '.';
    p = writePadded(p, year, 4);
    *p = '\0';
}

DateTime& dateTimeStorage()
{
    static DateTime dateTime{};
    return dateTime;
}

} // namespace app
