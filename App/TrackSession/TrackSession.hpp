#pragma once

#include <cstddef>
#include <cstdint>

#include "TrackSessionUtility.hpp"

namespace app::delta
{

constexpr int64_t SF_GATE_RADIUS_MM = 12000;
constexpr int64_t SF_GATE_RADIUS_SQ = SF_GATE_RADIUS_MM * SF_GATE_RADIUS_MM;

enum class SessionState {
    NORMAL,
    LEARNING,
    FIRST_POS
};

class TrackSession {
private:
    SessionState session_state{ SessionState::FIRST_POS };

    int64_t lat0{};
    int64_t lon0{};

    int64_t cos_lat0{}; // * 10^6

    Point sf_point{};
    int64_t sf_dir_x{};
    int64_t sf_dir_y{};

    uint32_t moving_samples_count{};

    int32_t delta{};
    uint32_t fastest_lap = UINT32_MAX;
    
    uint16_t lap_count = 0;

    bool in_sf_gate = false;
    bool wait_first_cross = true;

    int64_t prev_sf_proj{};
    uint32_t prev_t{};   
    bool has_prev_sf_proj{ false };

    std::size_t last_ref_idx{};

    void startTimer();
    void resetTimer(uint32_t offset_ms = 0);

    void findStartFinishPoint(std::size_t p0_idx, int64_t eps);

    void findFirstPos(int32_t& lat, int32_t& lon, int32_t& height, int32_t& velN, int32_t& velE, int32_t& headMot);
    void learning(int32_t& lat, int32_t& lon, int32_t& height, int32_t& velN, int32_t& velE, int32_t& headMot);
    void normal(int32_t& lat, int32_t& lon, int32_t& height, int32_t& velN, int32_t& velE, int32_t& headMot);
public:
    TrackSession() = default;

    void start();

    void processData(int32_t& lat, int32_t& lon, int32_t& height, int32_t& velN, int32_t& velE, int32_t& headMot,
                     uint8_t fixType = 3, bool gnssFixOK = true, uint32_t sAcc = 0);   
};

}