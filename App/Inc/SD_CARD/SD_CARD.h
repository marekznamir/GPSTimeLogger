#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SD_MOUNT_SUCCESS,
    SD_MOUNT_NO_CARD_FAIL,
    SD_MOUNT_MOUNT_FAIL
} SD_MOUNT_RES;

typedef enum {
    FR_SUCCESS,
    FR_FILE_MISSING,
    FR_PATH_MISSING,
    FR_ERROR
} FR_SEARCH_RES;

SD_MOUNT_RES SD_MOUNT();

FR_SEARCH_RES fr_search(char* fname);

void SD_INIT();

#ifdef __cplusplus
}
#endif