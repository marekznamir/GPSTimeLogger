#ifndef _JSON_UTILITY_H_
#define _JSON_UTILITY_H_

#define JSMN_STATIC
#include "SD_CARD/Extern/jsmn/jsmn.h"

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    uint16_t brightness;
} SettingsParam;

int jsoneq(const char *json, jsmntok_t *tok, const char *s);

SettingsParam parse_settings(const char *json_buf, size_t len);

#endif