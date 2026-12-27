#pragma once

#include <cstddef>
#include <cstdint>

#include "Common/Cords.hpp"
#include "Common/EventStructures.hpp"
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

enum class SessionAction {
    None,
    LearningFinished,
};

struct SessionTelemetry {
    int32_t deltaMs{0};
    uint32_t fastestLapMs{UINT32_MAX};
    uint32_t currentLapTimeMs{0};
    uint32_t velMmS{0};
    uint16_t lapCount{0};
    SessionState state{SessionState::FIRST_POS};
    bool valid{false};
};

SessionTelemetry& telemetryStorage();

class TrackSession {
private:
    SessionState session_state{ SessionState::FIRST_POS };

    uint32_t startTime{};
    uint32_t sessionStartTime{};

    int64_t lat0{};
    int64_t lon0{};

    int64_t cos_lat0{}; // * 10^6

    Point sf_point{};
    int64_t sf_dir_x{};
    int64_t sf_dir_y{};

    uint32_t moving_samples_count{};

    int32_t _delta{};
    uint32_t fastest_lap = UINT32_MAX;
    uint32_t _current_lap_time{0};
    uint32_t _vel{0}; // [mm/s]
    
    uint16_t lap_count = 0;

    bool in_sf_gate = false;
    bool wait_first_cross = true;

    int64_t prev_sf_proj{};
    uint32_t prev_t{};   
    bool has_prev_sf_proj{ false };

    std::size_t last_ref_idx{};

    void startTimer(uint32_t itow);
    void resetTimer(uint32_t itow, uint32_t offset);
    uint32_t getElapsedLapMs(uint32_t itow) const;
    uint32_t getElapsedSessionMs(uint32_t itow) const;

    void findStartFinishPoint(std::pmr::vector<Point>& refLap, std::size_t p0_idx, int64_t eps);

    void findFirstPos(int32_t lat, int32_t lon, uint32_t iTOW);
    SessionAction learning(int32_t lat, int32_t lon, int32_t headMot, uint32_t iTOW, std::pmr::vector<Point>& refLap, std::pmr::vector<Point>& currLap);
    void normal(int32_t lat, int32_t lon, int32_t headMot, uint32_t iTOW, std::pmr::vector<Point>& refLap, std::pmr::vector<Point>& currLap);
public:
    TrackSession() = default;

    void start(Laps& laps);

    SessionAction processData(const GpsEvent& gpsEvent, Laps& laps);

    int32_t delta() const { return _delta; }
    uint32_t fastestLap() const { return fastest_lap; }
    uint32_t currentLapTime() const { return _current_lap_time; }
    uint32_t vel() const { return _vel; }
    SessionTelemetry telemetry() const;
};

}