#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include "Common/Cords.hpp"

namespace app::delta
{

std::pair<int32_t, int32_t> gpstoxy(int32_t lat, int32_t lon, int64_t lat0, int64_t lon0, int64_t cosLat0);

int64_t perpendicularDistanceSquared(const Point& p0, const Point& p1, const Point& p2);

std::pair<std::size_t, Point*> douglasPeucker(Point* data, std::size_t size, int64_t eps_squared);

}