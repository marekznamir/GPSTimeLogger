#pragma once

#include <stdint.h>

typedef struct {
    uint16_t brightness_level;
} DeviceCfg_t;

extern DeviceCfg_t DeviceCfg;

void device_cfg_init();