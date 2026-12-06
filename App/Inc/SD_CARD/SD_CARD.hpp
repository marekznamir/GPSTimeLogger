#ifndef _SD_CARD_H_
#define _SD_CARD_H_

#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"

#include <cstddef>
#include <cstdint>

using SdCmdId = uint8_t;
constexpr SdCmdId SD_CMD_SAVE_SETTINGS = 0x01;
constexpr SdCmdId SD_CMD_SAVE_TRACK    = 0x02;

struct SDPoint {
    int32_t x;
    int32_t y;
    uint32_t t;
    int32_t headMot;
};

struct SDTrackMetadata {
    int64_t lat0;
    int64_t lon0;
    int64_t sf_dir_x;
    int64_t sf_dir_y;
    int32_t sf_x;
    int32_t sf_y;
    int32_t sf_head_mot;
    uint32_t fastest_lap;
    uint32_t id = 0;
};

struct SDCords {
    std::size_t (*get_size)() = nullptr;
    SDPoint (*get_point)(std::size_t idx) = nullptr;
};

void set_sd_cords(std::size_t (*get_size)(), SDPoint (*get_point)(std::size_t idx));


// static struct {
//     DIR config_dir;
//     DIR tracks_dir;
//     DIR sessions_dir;
// } FS_CONTEXT;

uint8_t SD_MOUNT();

FRESULT fr_search_file(char* fname);

void SD_INIT();

void save_settings();

bool prepare_track_save(const SDTrackMetadata& metadata);

void cancel_track_save();

void save_pending_track();

#endif