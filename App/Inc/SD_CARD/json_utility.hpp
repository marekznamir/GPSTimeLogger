#ifndef _JSON_UTILITY_H_
#define _JSON_UTILITY_H_

#define JSMN_STATIC
#include "SD_CARD/Extern/jsmn/jsmn.h"

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

int jsoneq(const char *json, jsmntok_t *tok, const char *s);

void parse_settings(const char *json_buf, size_t len);

void parse_track_json(const char* json_buf, size_t len);

int json_update_uint(char *json_buf, size_t buf_size, const char *key, uint16_t new_val);

#endif