#pragma once

#include <stdint.h>

typedef struct {
    uint16_t brightness_level;
} DeviceCfg_t;

extern DeviceCfg_t DeviceCfg;

static void device_cfg_init()
{
    DeviceCfg.brightness_level = 0;
}