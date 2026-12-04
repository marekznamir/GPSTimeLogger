#pragma once

#include <memory_resource>
#include <map>
#include <stdint.h>

typedef struct {
    uint16_t brightness_level;
} DeviceCfg_t;

extern DeviceCfg_t DeviceCfg;

void device_cfg_init();

extern std::pmr::monotonic_buffer_resource map_pool;
extern std::pmr::map<uint8_t, uint16_t> track_map;





