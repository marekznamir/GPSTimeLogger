#include "AppContext.hpp"

DeviceCfg_t DeviceCfg;

void device_cfg_init()
{
    DeviceCfg.brightness_level = 0;
}

constexpr std::size_t TRACK_MAP_MAX_LEAVES = 256;
constexpr std::size_t TRACK_MAP_LEAVE_SIZE = 8 + 16; // 8 for uint8_t as key + 16 uint16_t for val

alignas(std::max_align_t) static uint8_t track_map_buf[TRACK_MAP_MAX_LEAVES * TRACK_MAP_LEAVE_SIZE];

std::pmr::monotonic_buffer_resource map_pool{
    track_map_buf, sizeof(track_map_buf), std::pmr::null_memory_resource()
};

std::pmr::map<uint8_t, uint16_t> track_map{&map_pool};

/*

TODO:
Wizualizacja nauczania toru na display,
zapisanie toru
ladowanie torow przy wlaczeniu

*/