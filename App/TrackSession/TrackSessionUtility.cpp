#include "TrackSessionUtility.hpp"

namespace app::delta
{

std::pair<int32_t, int32_t> gpstoxy(int32_t lat, int32_t lon, int64_t lat0, int64_t lon0, int64_t cosLat0)
{
    constexpr int64_t R_MM = 6378137LL * 1000LL; // earths radius [mm]
    constexpr int64_t RAD_TO_DEG1E7 = 572957795LL; // (180 * 10^7) / pi

    int32_t x = static_cast<int32_t>((((R_MM * (static_cast<int64_t>(lon) - lon0)) / RAD_TO_DEG1E7) * cosLat0) / 1000000); // [mm]
    int32_t y = static_cast<int32_t>((R_MM * (static_cast<int64_t>(lat) - lat0)) / RAD_TO_DEG1E7); // [mm]
    return { x, y };
}

int64_t perpendicularDistanceSquared(const Point& p0, const Point& p1, const Point& p2)
{
    int64_t dx = (static_cast<int64_t>(p2._x) - p1._x) / 100; // [dm] 
    int64_t dy = (static_cast<int64_t>(p2._y) - p1._y) / 100; // [dm]
    int64_t den = dx * dx + dy * dy;
    if (den == 0)
    {
        return hypotsqrd(p0, p1);
    }
    int64_t px = (static_cast<int64_t>(p0._x) - p1._x) / 100; // [dm]
    int64_t py = (static_cast<int64_t>(p0._y) - p1._y) / 100; // [dm]
    int64_t num = dy * px - dx * py;
    return ((num * num) / den) * 10000; // [mm^2]
}

std::pair<std::size_t, Point*> douglasPeucker(Point* data, std::size_t size, int64_t eps_squared)
{
    if(size <= 2)
    {
        return { size, data };
    }

    static std::size_t pending_ends[MAX_CORDS_NUM_OF_POINTS];
    std::size_t stack_top{};

    std::pair<std::size_t, Point*> best{ 0, data };
    int64_t best_len{ -1 };

    std::size_t first{};
    std::size_t last{ size - 1 };

    while(true)
    {
        std::size_t idx{};
        int64_t d_max{};

        for(std::size_t i{first + 1}; i < last; i++)
        {
            int64_t d = perpendicularDistanceSquared(data[i], data[first], data[last]);
            if(d > d_max)
            {
                d_max = d;
                idx = i;
            }
        }

        if(d_max > eps_squared)
        {
            pending_ends[stack_top++] = last;
            last = idx;
            continue;
        }

        int64_t len = hypotsqrd(data[first], data[last]);
        if(len >= best_len)
        {
            best_len = len;
            best = std::pair{ last - first + 1, data + first };
        }

        if(stack_top == 0)
        {
            break;
        }

        first = last;
        last = pending_ends[--stack_top];
    }

    return best;
}

uint32_t diffItow(uint32_t nowItow, uint32_t startItow)
{
    if (nowItow >= startItow)
    {
        return nowItow - startItow;
    }
    if ((startItow - nowItow) > (MAX_ITOW_VAL / 2U))
    {
        return (MAX_ITOW_VAL - startItow) + nowItow;
    }
    return 0;
}

}