#include "SD_CARD/SD_CARD.h"
#include "bsp_driver_sd.h"
#include "ff.h"

FRESULT SD_MOUNT()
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

FRESULT fr_search(char* fname)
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
    -.config/default.cfg
    -tracks/example.trck
    -session/{track_id}_{date}.sesh
    */

    char* CONFIG_DIR_PATH = ".config";
    char* SESSIONS_DIR_PATH = "sessions";
    char* TRACKS_DIR_PATH = "tracks";

    // check for config dir if exists

    f_mkdir(CONFIG_DIR_PATH);
    f_mkdir(SESSIONS_DIR_PATH);
    f_mkdir(TRACKS_DIR_PATH);
}