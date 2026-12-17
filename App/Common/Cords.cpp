#include "Cords.hpp"
#include <memory_resource>

namespace app 
{

Laps& lapsStorage()
{
    constexpr std::size_t LAP_BUF_SIZE = MAX_CORDS_NUM_OF_POINTS * sizeof(Point);
    alignas(std::max_align_t) static uint8_t lapsBuf[2 * LAP_BUF_SIZE];

    // Both vectors share one buffer resource so std::swap(curr, ref) stays O(1) without allocator mismatch.
    static std::pmr::monotonic_buffer_resource mbr{
        lapsBuf, sizeof(lapsBuf)
    };

    static Laps laps{
        std::pmr::vector<Point>{&mbr},
        std::pmr::vector<Point>{&mbr}
    };

    return laps;
}

void cordsInit()
{
    auto& laps = lapsStorage();

    laps.ref.reserve(MAX_CORDS_NUM_OF_POINTS);
    laps.curr.reserve(MAX_CORDS_NUM_OF_POINTS);
}

int64_t hypotsqrd(const Point& a, const Point& b)
{
    int64_t dx = a._x - b._x;
    int64_t dy = a._y - b._y;
    return (dx * dx + dy * dy);
}

bool Point::inRange(const Point& other) const
{
    constexpr int64_t tolerance = 6000 * 6000; 

    return hypotsqrd(*this, other) < tolerance ? true : false;
}

bool Point::isSameDirection(const Point& other) const
{
    constexpr int32_t FULL_CIRCLE_DEG = 36000000; // * 10^5
    constexpr int32_t HALF_CIRCLE_DEG = 18000000; // * 10^5
    constexpr int32_t MAX_HEADING_DIFF_DEG = 4500000; // 45 deg * 10^5

    int32_t diff = _headMot - other._headMot;
    if (diff < 0)
    {
        diff = -diff;
    }

    diff %= FULL_CIRCLE_DEG;
    
    if (diff > HALF_CIRCLE_DEG)
    {
        diff = FULL_CIRCLE_DEG - diff;
    }

    return diff <= MAX_HEADING_DIFF_DEG;
}

}