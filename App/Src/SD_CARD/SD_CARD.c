#include "SD_CARD/SD_CARD.h"
#include "ff.h"

SD_MOUNT_RES SD_MOUNT()
{
    if(BSP_SD_IsDetected() != SD_PRESENT)
    {
        return SD_MOUNT_NO_CARD_FAIL;
    }

    FRESULT res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1);

    if(res != FR_OK)
    {
        return SD_MOUNT_MOUNT_FAIL;
    }

    return SD_MOUNT_SUCCESS;
}

FR_SEARCH_RES fr_search(char* fname)
{
    FRESULT fr;
    FILINFO fno;

    fr = f_stat((const TCHAR*)fname, &fno);

    switch (fr)
    {
        case FR_OK:
            return FR_SUCCESS;
        case FR_NO_FILE:
            return FR_FILE_MISSING;
        case FR_NO_PATH:
            return FR_PATH_MISSING;
        default:
            return FR_ERROR;
    }
}

void SD_INIT()
{
    SD_MOUNT();

    /*
    search for dirs and files that should exist, if not, create them;
    -.config/
    -sessions/
    -.config/default.cfg
    */

    char* CONFIG_DIR_PATH = ".config";
    char* SESSIONS_DIR_PATH = "sessions";

    // check for config dir if exists

    f_mkdir(CONFIG_DIR_PATH);
    f_mkdir(SESSIONS_DIR_PATH);
}