#include "SD_CARD/json_utility.h"

int jsoneq(const char *json, jsmntok_t *tok, const char *s) 
{
    if (tok->type == JSMN_STRING && (int)strlen(s) == tok->end - tok->start &&
        strncmp(json + tok->start, s, tok->end - tok->start) == 0) 
        {
            return 0;
        }
    return -1;
}

SettingsParam parse_settings(const char *json_buf, size_t len)
{
    jsmn_parser p;
    jsmntok_t t[32];

    jsmn_init(&p);
    int r = jsmn_parse(&p, json_buf, len, t, sizeof(t) / sizeof(t[0]));

    if (r < 1 || t[0].type != JSMN_OBJECT)
    {

    }

    SettingsParam settings_param;

    for (int i = 1; i < r; i++)
    {
        if (jsoneq(json_buf, &t[i], "Brightness") == 0 && (i + 1) < r)
        {
            settings_param.brightness = (uint8_t)strtol(json_buf + t[i + 1].start, NULL, 10);
            i++;
        }
    }
}