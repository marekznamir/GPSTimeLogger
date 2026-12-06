#include "SD_CARD/SD_CARD.hpp"
#include "SD_CARD/json_utility.hpp"
#include "AppContext.hpp"

#include "bsp_driver_sd.h"
#include "ff.h"

#include <cstdio>
#include <cstring>

uint8_t SDCard::mount()
{
    if (BSP_SD_IsDetected() != SD_PRESENT)
    {
        return SD_NOT_PRESENT;
    }

    FRESULT res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1);
    if (res != FR_OK)
    {
        return res;
    }

    return FR_OK;
}

FRESULT SDCard::search_file(const char* fname)
{
    FILINFO fno;
    return f_stat((const TCHAR*)fname, &fno);
}

void SDCard::init()
{
    mount();

    const char* CONFIG_DIR_PATH = ".config";
    const char* SESSIONS_DIR_PATH = "sessions";
    const char* TRACKS_DIR_PATH = "tracks";
    const char* TRACKS_BIN_DIR_PATH = "tracks/bin";

    f_mkdir(CONFIG_DIR_PATH);
    f_mkdir(SESSIONS_DIR_PATH);
    f_mkdir(TRACKS_DIR_PATH);
    f_mkdir(TRACKS_BIN_DIR_PATH);

    FIL settings_cfg;
    FRESULT settings_cfg_fr = f_open(&settings_cfg, (const TCHAR*)".config/settings.cfg", FA_READ);
    if (settings_cfg_fr == FR_OK)
    {
        char json_buf[128];
        UINT br = 0;

        if (f_read(&settings_cfg, json_buf, sizeof(json_buf) - 1, &br) == FR_OK && br > 0)
        {
            json_buf[br] = '\0';
            parse_settings(json_buf, br);
        }
    }
    else if (settings_cfg_fr == FR_NO_FILE)
    {
        if (f_open(&settings_cfg, ".config/settings.cfg", FA_CREATE_NEW | FA_WRITE) == FR_OK)
        {
            const char* JSON_STRING = "{\n\"Brightness\": 0\n}";
            UINT btw = strlen(JSON_STRING);
            UINT bw = 0;
            f_write(&settings_cfg, JSON_STRING, btw, &bw);
        }
    }
    f_close(&settings_cfg);
}

void SDCard::save_settings()
{
    FIL settings_cfg;
    char json_buf[128];
    UINT br = 0;

    if (f_open(&settings_cfg, ".config/settings.cfg", FA_READ | FA_WRITE) != FR_OK)
    {
        return;
    }

    if (f_read(&settings_cfg, json_buf, sizeof(json_buf) - 1, &br) == FR_OK && br > 0)
    {
        json_buf[br] = '\0';

        int new_len = json_update_uint(json_buf, sizeof(json_buf), "Brightness", DeviceCfg.brightness_level);
        if (new_len > 0)
        {
            UINT bw = 0;
            f_lseek(&settings_cfg, 0);
            f_write(&settings_cfg, json_buf, (UINT)new_len, &bw);
            f_truncate(&settings_cfg);
        }
    }

    f_close(&settings_cfg);
}

bool SDCard::set_track_data(const SDTrackMetadata& metadata)
{
    if (track_save_busy_.load())
    {
        return false;
    }

    current_track_ = metadata;
    track_save_busy_.store(true, std::memory_order_release);
    return true;
}

void SDCard::cancel_track_save()
{
    track_save_busy_.store(false, std::memory_order_release);
}

void SDCard::save_track()
{
    if (!track_save_busy_.load(std::memory_order_acquire))
    {
        return;
    }

    const SDTrackMetadata meta = current_track_;

    char json_buf[384];
    const int json_len = format_track_json(json_buf, sizeof(json_buf), meta);
    if (json_len > 0)
    {
        FIL trck_file;
        if (f_open(&trck_file, "tracks/1.trck", FA_CREATE_ALWAYS | FA_WRITE) == FR_OK)
        {
            UINT bw = 0;
            f_write(&trck_file, json_buf, static_cast<UINT>(json_len), &bw);
            f_close(&trck_file);
        }
    }

    track_save_busy_.store(false);
}
