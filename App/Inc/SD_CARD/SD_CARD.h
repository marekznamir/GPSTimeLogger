#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

FRESULT SD_MOUNT();

FRESULT fr_search(char* fname);

void SD_INIT();

#ifdef __cplusplus
}
#endif