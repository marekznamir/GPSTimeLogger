#pragma once

#include <cstdint>
#include <vector>

namespace app 
{

struct Point {
    int32_t _x;
    int32_t _y;
    uint32_t _t;
    int32_t _headMot;

    bool inRange(Point& other);
    bool isSameDirection(const Point& other) const;
};

int64_t hypotsqrd(Point& a, Point& b);

extern std::pmr::vector<Point> refLap;
extern std::pmr::vector<Point> currLap;

constexpr std::size_t MAX_CORDS_NUM_OF_POINTS = 6000; // 10 minutes of driving at 10hz

void cordsInit();

}