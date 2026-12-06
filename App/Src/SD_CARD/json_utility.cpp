#include "SD_CARD/json_utility.hpp"
#include "SD_CARD/SD_CARD.hpp"
#include "AppContext.hpp"

#include <charconv>

namespace {

bool append_str(char *dst, size_t dst_size, size_t &offset, const char *src)
{
    const size_t len = strlen(src);
    if (offset + len >= dst_size)
    {
        return false;
    }
    memcpy(dst + offset, src, len);
    offset += len;
    dst[offset] = '\0';
    return true;
}

bool append_i64_field(char *dst, size_t dst_size, size_t &offset, const char *key, int64_t val, bool comma)
{
    char num_buf[24];
    auto [ptr, ec] = std::to_chars(num_buf, num_buf + sizeof(num_buf) - 1, val);
    if (ec != std::errc{})
    {
        return false;
    }
    *ptr = '\0';

    if (!append_str(dst, dst_size, offset, "  \"") ||
        !append_str(dst, dst_size, offset, key) ||
        !append_str(dst, dst_size, offset, "\": ") ||
        !append_str(dst, dst_size, offset, num_buf) ||
        !append_str(dst, dst_size, offset, comma ? ",\n" : "\n"))
    {
        return false;
    }
    return true;
}

} // namespace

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

int format_track_json(char *json_buf, size_t buf_size, const SDTrackMetadata &meta)
{
    if (json_buf == nullptr || buf_size < 4)
    {
        return -1;
    }

    size_t offset = 0;
    json_buf[0] = '\0';

    if (!append_str(json_buf, buf_size, offset, "{\n") ||
        !append_i64_field(json_buf, buf_size, offset, "id",          static_cast<int64_t>(meta.id),          true) ||
        !append_i64_field(json_buf, buf_size, offset, "lat0",        meta.lat0,                              true) ||
        !append_i64_field(json_buf, buf_size, offset, "lon0",        meta.lon0,                              true) ||
        !append_i64_field(json_buf, buf_size, offset, "sf_dir_x",    meta.sf_dir_x,                          true) ||
        !append_i64_field(json_buf, buf_size, offset, "sf_dir_y",    meta.sf_dir_y,                          true) ||
        !append_i64_field(json_buf, buf_size, offset, "sf_x",        static_cast<int64_t>(meta.sf_x),        true) ||
        !append_i64_field(json_buf, buf_size, offset, "sf_y",        static_cast<int64_t>(meta.sf_y),        true) ||
        !append_i64_field(json_buf, buf_size, offset, "sf_head_mot", static_cast<int64_t>(meta.sf_head_mot), true) ||
        !append_i64_field(json_buf, buf_size, offset, "fastest_lap", static_cast<int64_t>(meta.fastest_lap), false) ||
        !append_str(json_buf, buf_size, offset, "}\n"))
    {
        return -1;
    }

    return static_cast<int>(offset);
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
            auto [ptr, ec] = std::to_chars(val_str, val_str + sizeof(val_str), new_val);
            if (ec != std::errc{})
            {
                return -1;
            }
            const int val_len = static_cast<int>(ptr - val_str);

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