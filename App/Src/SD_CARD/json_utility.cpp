#include "SD_CARD/json_utility.hpp"
#include "AppContext.hpp"
#include <stdio.h>

int jsoneq(const char *json, jsmntok_t *tok, const char *s) 
{
    if (tok->type == JSMN_STRING && (int)strlen(s) == tok->end - tok->start &&
        strncmp(json + tok->start, s, tok->end - tok->start) == 0) 
        {
            return 0;
        }
    return -1;
}

void parse_settings(const char *json_buf, size_t len)
{
    jsmn_parser p;
    jsmntok_t t[32];

    jsmn_init(&p);
    int r = jsmn_parse(&p, json_buf, len, t, sizeof(t) / sizeof(t[0]));

    if (r < 1 || t[0].type != JSMN_OBJECT)
    {

    }

    for (int i = 1; i < r; i++)
    {
        if (jsoneq(json_buf, &t[i], "Brightness") == 0 && (i + 1) < r)
        {
            DeviceCfg.brightness_level = (uint8_t)strtol(json_buf + t[i + 1].start, NULL, 10);
            i++;
        }
    }
}

void parse_track_json(const char* json_buf, size_t len)
{
    jsmn_parser p;
    jsmntok_t t[32];

    jsmn_init(&p);
    int r = jsmn_parse(&p, json_buf, len, t, sizeof(t) / sizeof(t[0]));

    if (r < 1 || t[0].type != JSMN_OBJECT)
    {

    }

    constexpr std::size_t KEYS_SIZE = 9;

    const char* keys[] = {
        "id",
        "lat0",
        "lon0",
        "sf_dir_x",
        "sf_dir_y",
        "sf_x",
        "sf_y",
        "sf_head_mot",
        "fastest_lap"
    };

    int64_t values[KEYS_SIZE];

    auto find_val_from_key_lambda([&](int64_t* value){
        for (int j = 1; j < r; j++)
        {
            if (jsoneq(json_buf, &t[j], keys[i]) == 0 && (j + 1) < r)
            {
                value = (uint8_t)strtoll(json_buf + t[j + 1].start, NULL, 10);
                j++;
            }
        }
    })

    for(size_t i{}; i < KEYS_SIZE; i++)
    {
        
    }


}

int json_update_uint(char *json_buf, size_t buf_size, const char *key, uint16_t new_val)
{
    jsmn_parser p;
    jsmntok_t t[32];
    size_t cur_len = strlen(json_buf);

    jsmn_init(&p);
    int r = jsmn_parse(&p, json_buf, cur_len, t, sizeof(t) / sizeof(t[0]));
    if (r < 1 || t[0].type != JSMN_OBJECT)
    {
        return -1;
    }

    for (int i = 1; i < r; i++)
    {
        if (jsoneq(json_buf, &t[i], key) == 0 && (i + 1) < r)
        {
            jsmntok_t *val_tok = &t[i + 1];

            char val_str[16];
            int val_len = snprintf(val_str, sizeof(val_str), "%u", new_val);
            if (val_len < 0)
            {
                return -1;
            }

            int old_val_len = val_tok->end - val_tok->start;
            size_t new_total_len = cur_len - old_val_len + (size_t)val_len;

            if (new_total_len >= buf_size)
            {
                return -1; 
            }

            memmove(
                json_buf + val_tok->start + val_len,
                json_buf + val_tok->end,
                cur_len - val_tok->end + 1
            );

            memcpy(json_buf + val_tok->start, val_str, (size_t)val_len);

            return (int)new_total_len;
        }
    }

    return -1;
}