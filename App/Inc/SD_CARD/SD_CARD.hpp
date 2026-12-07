#ifndef _SD_CARD_H_
#define _SD_CARD_H_

#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"
#include "Delta/Inc/Cords.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>

class TemporaryLatLon {
public:
    int32_t _lat;
    int32_t _lon;

    void update(int32_t lat, int32_t lon);
};

extern TemporaryLatLon tempLatLon;

using SdCmdId = uint8_t;
constexpr SdCmdId SD_CMD_SAVE_SETTINGS      = 0x01;
constexpr SdCmdId SD_CMD_SAVE_TRACK         = 0x02;
constexpr SdCmdId SD_CMD_SAVE_FASTEST_LAP   = 0x03;
constexpr SdCmdId SD_CMD_SESSION_LOG_APPEND = 0x04;
constexpr SdCmdId SD_CMD_SESSION_CLOSE      = 0x05;

struct SDTrackMetadata {
    int64_t lat0;
    int64_t lon0;
    int64_t sf_dir_x;
    int64_t sf_dir_y;
    int32_t sf_x;
    int32_t sf_y;
    int32_t sf_head_mot;
    uint32_t fastest_lap;
    uint32_t id = 1;
};

class SDCard {
private:
    static constexpr std::size_t SESSION_CHUNK_POINTS = 64;
    static constexpr std::size_t SESSION_RING_CHUNKS  = 128;

    SDTrackMetadata current_track_{};
    uint32_t next_track_id_{1};
    uint32_t active_track_id_{0};

    std::atomic<bool> track_save_busy_{false};
    std::atomic<bool> fl_save_busy_{false};
    std::atomic<bool> session_stream_enabled_{false};
    std::atomic<bool> append_cmd_queued_{false};

    alignas(32) Delta::Point fl_save_buf_[Delta::MAX_CORDS_SIZE]{};
    std::size_t fl_save_count_{0};

    char pending_session_date_[32]{"0000-00-00_00-00-00"};

    alignas(32) Delta::Point session_chunks_[SESSION_RING_CHUNKS][SESSION_CHUNK_POINTS]{};
    std::size_t session_chunk_counts_[SESSION_RING_CHUNKS]{};
    uint32_t session_chunk_epochs_[SESSION_RING_CHUNKS]{};
    std::size_t partial_count_{0};
    std::atomic<uint32_t> ring_head_{0};
    std::atomic<uint32_t> ring_tail_{0};
    uint32_t producer_epoch_{0};
    uint32_t pending_track_epoch_{0};
    uint32_t active_file_epoch_{0};

    FIL session_file_{};
    bool session_file_open_{false};

    bool write_track_json(const SDTrackMetadata& meta);
    bool write_fl_bin(uint32_t track_id, const Delta::Point* pts, std::size_t count);
    void notify_session_append();
    void commit_partial_chunk(uint32_t head);

public:
    SDCard() = default;

    uint8_t mount();
    FRESULT search_file(const char* fname);
    void init();

    void save_settings();

    bool set_track_data(const SDTrackMetadata& metadata, const char* session_date_str = nullptr);
    void cancel_track_save();
    bool set_fastest_lap_data(const Delta::Cords* cords);
    void cancel_fastest_lap_save();
    bool append_session_log(const Delta::Cords* cords);
    void request_session_close();

    void save_track();
    void save_fastest_lap();
    void append_session_chunks();
    void close_session();
    void load_tracks();
};

#endif