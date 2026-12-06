#ifndef _JSON_UTILITY_H_
#define _JSON_UTILITY_H_

#define JSMN_STATIC
#include "SD_CARD/Extern/jsmn/jsmn.h"

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

struct SDTrackMetadata;

int jsoneq(const char *json, jsmntok_t *tok, const char *s);

void parse_settings(const char *json_buf, size_t len);

int format_track_json(char *json_buf, size_t buf_size, const SDTrackMetadata &meta);

int json_update_uint(char *json_buf, size_t buf_size, const char *key, uint16_t new_val);

#endif