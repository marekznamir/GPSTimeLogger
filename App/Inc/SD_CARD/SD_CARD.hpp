#ifndef _SD_CARD_H_
#define _SD_CARD_H_

#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"

#include <atomic>
#include <cstdint>

using SdCmdId = uint8_t;
constexpr SdCmdId SD_CMD_SAVE_SETTINGS = 0x01;
constexpr SdCmdId SD_CMD_SAVE_TRACK    = 0x02;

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
    SDTrackMetadata current_track_{};
    std::atomic<bool> track_save_busy_{false};

public:
    SDCard() = default;

    uint8_t mount();
    FRESULT search_file(const char* fname);
    void init();

    void save_settings();

    bool set_track_data(const SDTrackMetadata& metadata);
    void cancel_track_save();
    void save_track();
};

#endif