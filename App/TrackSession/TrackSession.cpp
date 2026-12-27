#include "TrackSession.hpp"
#include "Common/Cords.hpp"
#include "TrackSessionUtility.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace app::delta
{

void TrackSession::startTimer(uint32_t itow)
{
    startTime = itow;
    sessionStartTime = startTime;
}

void TrackSession::resetTimer(uint32_t itow, uint32_t offset)
{
    offset %= MAX_ITOW_VAL;
    if (itow >= offset)
    {
        startTime = itow - offset;
    }
    else
    {
        startTime = MAX_ITOW_VAL - (offset - itow);
    }
}

uint32_t TrackSession::getElapsedLapMs(uint32_t itow) const
{
    return diffItow(itow, startTime);
}

uint32_t TrackSession::getElapsedSessionMs(uint32_t itow) const
{
    return diffItow(itow, sessionStartTime);
}

void TrackSession::findStartFinishPoint(std::pmr::vector<Point>& refLap, std::size_t p0_idx, int64_t eps)
{
    Point* lap_data = refLap.data() + p0_idx;
    std::size_t lap_size = refLap.size() - p0_idx;

    if (lap_size < 3)
    {
        sf_point = lap_size > 0 ? lap_data[0] : Point{};
        sf_dir_x = 0;
        sf_dir_y = 0;
        return;
    }

    std::size_t top_split_idx{};
    std::size_t bot_split_idx{};
    int64_t max_dist{};

    for (std::size_t i{1}; i < lap_size - 1; i++)
    {
        int64_t dist = hypotsqrd(lap_data[0], lap_data[i]);
        if (dist > max_dist)
        {
            max_dist = dist;
            top_split_idx = i;
        }
    }
    max_dist = 0;

    for (std::size_t i{1}; i < lap_size - 1; i++)
    {
        int64_t dist = hypotsqrd(lap_data[top_split_idx], lap_data[i]);
        if (dist > max_dist)
        {
            max_dist = dist;
            bot_split_idx = i;
        }
    }

    std::rotate(lap_data, lap_data + bot_split_idx, lap_data + lap_size);
    top_split_idx = (top_split_idx + lap_size - bot_split_idx) % lap_size;

    eps *= eps; // making eps^2

    auto first_half = douglasPeucker(lap_data, top_split_idx + 1, eps);
    auto second_half = douglasPeucker(lap_data + top_split_idx, lap_size - top_split_idx, eps);

    int64_t first_len = hypotsqrd(first_half.second[0], first_half.second[first_half.first - 1]);
    int64_t second_len = hypotsqrd(second_half.second[0], second_half.second[second_half.first - 1]);

    auto best = (first_len >= second_len) ? first_half : second_half;

    Point& A = best.second[0];
    Point& B = best.second[best.first - 1];

    sf_dir_x = static_cast<int64_t>(B._x) - A._x;
    sf_dir_y = static_cast<int64_t>(B._y) - A._y;

    Point* sf_ptr = best.second + best.first / 2;
    sf_point = *sf_ptr;

    //std::size_t orig_lap_sf_idx = (sf_ptr - lap_data + bot_split_idx) % lap_size;
    //sf_idx = p0_idx + orig_lap_sf_idx;               

    std::rotate(lap_data, sf_ptr, lap_data + lap_size);
}

void TrackSession::findFirstPos(int32_t lat, int32_t lon, uint32_t itow)
{
    constexpr uint32_t MIN_MOVING_SAMPLES = 5;
    moving_samples_count++;

    if (moving_samples_count < MIN_MOVING_SAMPLES)
    {
        return;
    }

    lon0 = static_cast<int64_t>(lon);
    lat0 = static_cast<int64_t>(lat);

    constexpr double PI = 3.14159265358979323846;
    double lat0_rad = (static_cast<double>(lat0) / 10000000.0) * (PI / 180.0);
    cos_lat0 = static_cast<int64_t>(std::cos(lat0_rad) * 1000000.0);

    session_state = SessionState::LEARNING;

    startTimer(itow);
}

SessionAction TrackSession::learning(int32_t lat, int32_t lon, int32_t headMot, uint32_t itow, std::pmr::vector<Point>& refLap, std::pmr::vector<Point>& currLap)
{
    uint32_t t = getElapsedLapMs(itow);
    _current_lap_time = t;

    if (refLap.size() < MAX_CORDS_NUM_OF_POINTS)
    {
        auto [x, y] = gpstoxy(lat, lon, lat0, lon0, cos_lat0);
        refLap.push_back(Point{ ._x = x, ._y = y, ._t = t, ._headMot = headMot });
    }

    if (refLap.size() < 2)
    {
        return SessionAction::None;
    }

    auto& curr_point = refLap[refLap.size() - 1];

    constexpr int64_t MIN_DEPARTURE_DIST_SQ = 20000 * 20000; // 20 m

    std::size_t search_limit = refLap.size() - 1;

    while (search_limit > 0 && hypotsqrd(curr_point, refLap[search_limit]) <= MIN_DEPARTURE_DIST_SQ) // Until we pass 20 meters, we won't proceed
    {
        search_limit--;
    }

    for (std::size_t i = 0; i < search_limit; i++)
    {
        if (curr_point.inRange(refLap[i]) && curr_point.isSameDirection(refLap[i]))
        {
            session_state = SessionState::NORMAL;

            auto t_loop_start = refLap[i]._t;
            auto t_loop_end   = curr_point._t;

            // Preserve chronological learning trajectory before findStartFinishPoint() rotates ref_lap
            currLap.clear();
            currLap = refLap;

            std::size_t lap_size = refLap.size() - i;

            findStartFinishPoint(refLap, i, 3000);

            uint32_t sf_t = sf_point._t;
            for (std::size_t j = 0; j < lap_size; j++)
            {
                Point& temp_point = refLap[i + j];
                if (temp_point._t >= sf_t)
                {
                    temp_point._t = temp_point._t - sf_t;
                }
                else
                {
                    temp_point._t = (temp_point._t - t_loop_start) + (t_loop_end - sf_t);
                }
                refLap[j] = temp_point;
            }
            refLap.resize(lap_size);
            fastest_lap  = t_loop_end - t_loop_start;
            _current_lap_time = 0;
            has_prev_sf_proj = false;
            wait_first_cross = true;

            currLap.clear();

            return SessionAction::LearningFinished;
        }
    }

    return SessionAction::None;
}

void TrackSession::normal(int32_t lat, int32_t lon, int32_t headMot, uint32_t itow, std::pmr::vector<Point>& refLap, std::pmr::vector<Point>& currLap)
{
    uint32_t t = getElapsedLapMs(itow);
    // uint32_t session_t = getElapsedSessionMs(itow);

    auto [x, y] = gpstoxy(lat, lon, lat0, lon0, cos_lat0);
    Point curr_point{ x, y, t, headMot };


    in_sf_gate = hypotsqrd(curr_point, sf_point) < SF_GATE_RADIUS_SQ;

    int64_t curr_sf_proj = (static_cast<int64_t>(curr_point._x) - sf_point._x) * sf_dir_x +
                       (static_cast<int64_t>(curr_point._y) - sf_point._y) * sf_dir_y;

    

    bool crossed_sf_plane = has_prev_sf_proj && in_sf_gate && curr_point.isSameDirection(sf_point) && (curr_sf_proj >= 0) && (prev_sf_proj < 0);

    const int64_t last_sf_proj = prev_sf_proj;
    const uint32_t last_t = prev_t;

    prev_sf_proj = curr_sf_proj;
    prev_t = t;
    has_prev_sf_proj = true;

    if(crossed_sf_plane)
    {
        auto t_prev = static_cast<int64_t>(last_t);
        auto t_curr = static_cast<int64_t>(t);
        int64_t den = curr_sf_proj - last_sf_proj;
        int64_t t_cross = t_prev + ((t_curr - t_prev) * -last_sf_proj) / den;
        auto dt_after = static_cast<uint32_t>(t_curr - t_cross);

        resetTimer(itow, dt_after);
        prev_t = dt_after;
        curr_point._t = dt_after;

        if (wait_first_cross)
        {
            wait_first_cross = false;
            _current_lap_time = dt_after;
            currLap.clear();
            currLap.push_back(curr_point);
            last_ref_idx = 0;
            return;
        }

        auto lap_time = static_cast<uint32_t>(t_cross);
        lap_count++;

        if(currLap.size() > 1 && lap_time < fastest_lap)
        {
            fastest_lap = lap_time;
            std::swap(currLap, refLap);
        }

        last_ref_idx = 0;
        _delta = 0;
        _current_lap_time = dt_after;
        currLap.clear();
        currLap.push_back(curr_point);

        return;
    }

    if(wait_first_cross) { return; }

    _current_lap_time = t;

    if (refLap.empty())
    {
        currLap.push_back(curr_point);
        return;
    }

    constexpr std::size_t WINDOW_BACK = 50; // how many points forward and backwards to check
    constexpr std::size_t WINDOW_FWD  = 50;
    // add, when max distance is at last idx, take larger probe!!!!!! TODO
    std::size_t start_idx = (last_ref_idx > WINDOW_BACK) ? (last_ref_idx - WINDOW_BACK) : 0; // to eliminate before 0
    std::size_t end_idx   = std::min(refLap.size() - 1, last_ref_idx + WINDOW_FWD); // to get maximum last point

    int64_t min_dist = INT64_MAX;
    std::size_t min_idx = start_idx;
    for(std::size_t i{start_idx}; i <= end_idx; i++)
    {
        int64_t dist = hypotsqrd(curr_point, refLap[i]);
        if (dist < min_dist)
        {
            min_dist = dist;
            min_idx = i;
        }
    }

    last_ref_idx = min_idx;

    _delta = static_cast<int32_t>(static_cast<int64_t>(curr_point._t) - static_cast<int64_t>(refLap[min_idx]._t));

    currLap.push_back(curr_point);
}

void TrackSession::start(Laps& laps)
{
    session_state = SessionState::FIRST_POS;

    startTime = 0;
    sessionStartTime = 0;

    laps.ref.clear();
    laps.curr.clear();

    lat0 = 0;
    lon0 = 0;
    cos_lat0 = 0;
    sf_point = Point{};

    moving_samples_count = 0;
    lap_count = 0;
    sf_dir_x = 0;
    sf_dir_y = 0;

    in_sf_gate = false;
    wait_first_cross = true;
    prev_sf_proj = 0;
    prev_t = 0;
    has_prev_sf_proj = false;

    last_ref_idx = 0;
    fastest_lap = UINT32_MAX;
    _delta = 0;
    _current_lap_time = 0;
    _vel = 0;
}

SessionAction TrackSession::processData(const GpsEvent& gpsEvent, Laps& laps)
{
    constexpr uint32_t MAX_SPEED_ACC_MM_S = 400; // [mm/s] (~1.44 km/h)
    if (!gpsEvent.fixValid || gpsEvent.fixType < 3 || gpsEvent.sAcc > MAX_SPEED_ACC_MM_S)
    {
        moving_samples_count = 0;
        if (!gpsEvent.fixValid || gpsEvent.fixType < 3)
        {
            _vel = 0;
        }
        return SessionAction::None;
    }

    _vel = (gpsEvent.gSpeed > 0) ? static_cast<uint32_t>(gpsEvent.gSpeed) : 0U;

    constexpr int64_t VEL_LIMIT = 555LL * 555LL; // [mm/s]
    if((static_cast<int64_t>(gpsEvent.velN) * static_cast<int64_t>(gpsEvent.velN)) +
       (static_cast<int64_t>(gpsEvent.velE) * static_cast<int64_t>(gpsEvent.velE)) < VEL_LIMIT)
    {
        moving_samples_count = 0;
        if (session_state == SessionState::NORMAL && !wait_first_cross)
        {
            _current_lap_time = getElapsedLapMs(gpsEvent.iTOW);
        }
        return SessionAction::None; // below 2 km/h not analysing anything
    }
    
    auto& refLap = laps.ref;
    auto& currLap = laps.curr;

    switch(session_state)
    {
        case SessionState::NORMAL:
        {
            normal(gpsEvent.lat, gpsEvent.lon, gpsEvent.headMot, gpsEvent.iTOW, refLap, currLap);
            break;
        }

        case SessionState::LEARNING:
        {
            return learning(gpsEvent.lat, gpsEvent.lon, gpsEvent.headMot, gpsEvent.iTOW, refLap, currLap);
        }
        case SessionState::FIRST_POS:
        {
            findFirstPos(gpsEvent.lat, gpsEvent.lon, gpsEvent.iTOW);
            break;
        }
    }

    return SessionAction::None;
}

SessionTelemetry TrackSession::telemetry() const
{
    return SessionTelemetry{
        _delta,
        fastest_lap,
        _current_lap_time,
        _vel,
        lap_count,
        session_state,
        true
    };
}

SessionTelemetry& telemetryStorage()
{
    static SessionTelemetry telemetry{};
    return telemetry;
}

}