#ifndef _SD_CARD_H_
#define _SD_CARD_H_

#include "fatfs.h"
#include "bsp_driver_sd.h"
#include "ff.h"

#include <stdint.h>


// static struct {
//     DIR config_dir;
//     DIR tracks_dir;
//     DIR sessions_dir;
// } FS_CONTEXT;

uint8_t SD_MOUNT();

FRESULT fr_search_file(char* fname);

void SD_INIT();

void save_settings();


#endif