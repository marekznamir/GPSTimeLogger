#pragma once

#include "Common/Cords.hpp"

namespace app::TrackSession
{

std::pair<int32_t, int32_t> gpstoxy(int32_t& lat, int32_t& lon);

int64_t perpendicularDistanceSquared(Point& p0, Point& p1, Point& p2);

std::pair<std::size_t, const Point*> douglasPeucker(Point* data, std::size_t size, int64_t eps_squared);

}