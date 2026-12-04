#include "SD_CARD/SD_CARD.hpp"
#include "SD_CARD/json_utility.hpp"
#include "AppContext.hpp"

#include "bsp_driver_sd.h"
#include "ff.h"

uint8_t SD_MOUNT()
{
    if(BSP_SD_IsDetected() != SD_PRESENT)
    {
        return SD_NOT_PRESENT;
    }

    FRESULT res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1);

    if(res != FR_OK)
    {
        return res;
    }

    return FR_OK;
}

FRESULT fr_search_file(char* fname)
{
    
    FRESULT fr;
    FILINFO fno;

    fr = f_stat((const TCHAR*)fname, &fno);

    switch (fr)
    {
        case FR_OK:
            return FR_OK;
        case FR_NO_FILE:
            return FR_NO_FILE;
        case FR_NO_PATH:
            return FR_NO_PATH;
        default:
            return fr;
    }
}

void SD_INIT()
{
    SD_MOUNT();

    /*
    search for dirs and files that should exist, if not, create them;
    -.config/
    -sessions/
    -tracks/O
    -.config/settings.cfg
    -tracks/example.trck
    -session/{track_id}_{date}.sesh
    */

    const char* CONFIG_DIR_PATH = ".config";
    const char* SESSIONS_DIR_PATH = "sessions";
    const char* TRACKS_DIR_PATH = "tracks";

    // check for config dir if exists

    f_mkdir(CONFIG_DIR_PATH);
    f_mkdir(SESSIONS_DIR_PATH);
    f_mkdir(TRACKS_DIR_PATH);

    FIL settings_cfg;

    FRESULT settings_cfg_fr = f_open(&settings_cfg, (const TCHAR*)".config/settings.cfg", FA_READ);
    if(settings_cfg_fr == FR_OK)
    {
        // created settings.cfg

        char json_buf[128];
        UINT br = 0;

        if (f_read(&settings_cfg, json_buf, sizeof(json_buf) - 1, &br) == FR_OK && br > 0)
        {
            json_buf[br] = '\0';
            parse_settings(json_buf, br);
        }
    }
    else if(settings_cfg_fr == FR_NO_FILE)
    {
        if (f_open(&settings_cfg, ".config/settings.cfg", FA_CREATE_NEW | FA_WRITE) == FR_OK)
        {
            const char* JSON_STRING = 
            "{ \"Brightness\": 0 }";

            UINT btw = strlen(JSON_STRING), bw;         /* File read/write count */
            FRESULT fr = f_write(&settings_cfg, JSON_STRING, btw, &bw);
        }
    }
    f_close(&settings_cfg);

    /* Find out how many tracks are there and collect their location */

    DIR tracks_dir; /* Directory object */
    if(f_opendir(&tracks_dir, "/tracks") == FR_OK)
    {
        FRESULT fr;     /* Return value */    
        FILINFO fno;    /* File information */

        fr = f_findfirst(&tracks_dir, &fno, "", "*.trck");

        while (fr == FR_OK && fno.fname[0])   /* Repeat while an item is found */
        {   
            // handle track information
            fr = f_findnext(&tracks_dir, &fno);           /* Search for next item */
        }
    }
}

void save_settings()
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


void create_track_file()
{
    
}
