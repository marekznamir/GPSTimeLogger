#include "SD_CARD/SD_CARD.hpp"
#include "SD_CARD/json_utility.hpp"
#include "AppContext.hpp"
#include "FreeRTOSWrapper.hpp"

#include "bsp_driver_sd.h"
#include "ff.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

TemporaryLatLon tempLatLon;

void TemporaryLatLon::update(int32_t lat, int32_t lon)
{
    _lat = lat;
    _lon = lon;
}

uint8_t SDCard::mount()
{
    if (BSP_SD_IsDetected() != SD_PRESENT)
    {
        return SD_NOT_PRESENT;
    }

    FRESULT res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1);
    if (res != FR_OK)
    {
        return res;
    }

    return FR_OK;
}

FRESULT SDCard::search_file(const char* fname)
{
    FILINFO fno;
    return f_stat((const TCHAR*)fname, &fno);
}

void SDCard::init()
{
    mount();

    const char* CONFIG_DIR_PATH = ".config";
    const char* SESSIONS_DIR_PATH = "sessions";
    const char* TRACKS_DIR_PATH = "tracks";
    const char* TRACKS_BIN_DIR_PATH = "tracks/bin";

    f_mkdir(CONFIG_DIR_PATH);
    f_mkdir(SESSIONS_DIR_PATH);
    f_mkdir(TRACKS_DIR_PATH);
    f_mkdir(TRACKS_BIN_DIR_PATH);

    FIL settings_cfg;
    FRESULT settings_cfg_fr = f_open(&settings_cfg, (const TCHAR*)".config/settings.cfg", FA_READ);
    if (settings_cfg_fr == FR_OK)
    {
        char json_buf[128];
        UINT br = 0;

        if (f_read(&settings_cfg, json_buf, sizeof(json_buf) - 1, &br) == FR_OK && br > 0)
        {
            json_buf[br] = '\0';
            parse_settings(json_buf, br);
        }
    }
    else if (settings_cfg_fr == FR_NO_FILE)
    {
        if (f_open(&settings_cfg, ".config/settings.cfg", FA_CREATE_NEW | FA_WRITE) == FR_OK)
        {
            const char* JSON_STRING = "{\n\"Brightness\": 0\n}";
            UINT btw = strlen(JSON_STRING);
            UINT bw = 0;
            f_write(&settings_cfg, JSON_STRING, btw, &bw);
        }
    }
    f_close(&settings_cfg);

    load_tracks();
}

void SDCard::save_settings()
{
    FIL settings_cfg;
    char json_buf[128];
    UINT br = 0;

    if (f_open(&settings_cfg, ".config/settings.cfg", FA_READ | FA_WRITE) != FR_OK)
    {
        return;
    }

    if (f_read(&settings_cfg, json_buf, sizeof(json_buf) - 1, &br) == FR_OK && br > 0)
    {
        json_buf[br] = '\0';

        int new_len = json_update_uint(json_buf, sizeof(json_buf), "Brightness", DeviceCfg.brightness_level);
        if (new_len > 0)
        {
            UINT bw = 0;
            f_lseek(&settings_cfg, 0);
            f_write(&settings_cfg, json_buf, (UINT)new_len, &bw);
            f_truncate(&settings_cfg);
        }
    }

    f_close(&settings_cfg);
}

bool SDCard::write_track_json(const SDTrackMetadata& meta)
{
    char path[32];
    std::snprintf(path, sizeof(path), "tracks/%lu.trck", static_cast<unsigned long>(meta.id));

    char json_buf[384];
    const int json_len = format_track_json(json_buf, sizeof(json_buf), meta);
    if (json_len <= 0)
    {
        return false;
    }

    FIL trck_file{};
    if (f_open(&trck_file, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
    {
        return false;
    }

    UINT bw = 0;
    const FRESULT wr = f_write(&trck_file, json_buf, static_cast<UINT>(json_len), &bw);
    f_close(&trck_file);
    return (wr == FR_OK && bw == static_cast<UINT>(json_len));
}

bool SDCard::write_fl_bin(uint32_t track_id, const Delta::Point* pts, std::size_t count)
{
    if (pts == nullptr || count == 0)
    {
        return false;
    }

    char path[48];
    std::snprintf(path, sizeof(path), "tracks/bin/%lu_fl.bin", static_cast<unsigned long>(track_id));

    FIL fl_file{};
    if (f_open(&fl_file, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
    {
        return false;
    }

    const UINT btw = static_cast<UINT>(count * sizeof(Delta::Point));
    UINT bw = 0;
    const FRESULT wr = f_write(&fl_file, pts, btw, &bw);
    f_close(&fl_file);
    return (wr == FR_OK && bw == btw);
}

bool SDCard::set_track_data(const SDTrackMetadata& metadata, const char* session_date_str)
{
    if (track_save_busy_.load(std::memory_order_acquire))
    {
        return false;
    }

    current_track_ = metadata;
    std::snprintf(
        pending_session_date_,
        sizeof(pending_session_date_),
        "%s",
        (session_date_str != nullptr && session_date_str[0] != '\0') ? session_date_str : "0000-00-00_00-00-00");

    partial_count_ = 0;
    pending_track_epoch_ = ++producer_epoch_;
    track_save_busy_.store(true, std::memory_order_release);
    session_stream_enabled_.store(true, std::memory_order_release);
    return true;
}

void SDCard::cancel_track_save()
{
    session_stream_enabled_.store(false, std::memory_order_release);
    track_save_busy_.store(false, std::memory_order_release);
}

bool SDCard::set_fastest_lap_data(const Delta::Cords* cords)
{
    if (cords == nullptr || cords->data == nullptr || cords->size == 0 ||
        cords->size > Delta::MAX_CORDS_SIZE || fl_save_busy_.load(std::memory_order_acquire))
    {
        return false;
    }

    std::memcpy(fl_save_buf_, cords->data, cords->size * sizeof(Delta::Point));
    fl_save_count_ = cords->size;
    fl_save_busy_.store(true, std::memory_order_release);
    return true;
}

void SDCard::cancel_fastest_lap_save()
{
    fl_save_busy_.store(false, std::memory_order_release);
}

void SDCard::notify_session_append()
{
    if (!append_cmd_queued_.exchange(true, std::memory_order_seq_cst))
    {
        const SdCmdId cmd = SD_CMD_SESSION_LOG_APPEND;
        if (sdCardQueueHandle == nullptr || osMessageQueuePut(sdCardQueueHandle, &cmd, 0, 0) != osOK)
        {
            append_cmd_queued_.store(false, std::memory_order_seq_cst);
        }
    }
}

void SDCard::commit_partial_chunk(uint32_t head)
{
    const uint32_t slot = head % SESSION_RING_CHUNKS;
    session_chunk_counts_[slot] = partial_count_;
    session_chunk_epochs_[slot] = producer_epoch_;
    partial_count_ = 0;
    ring_head_.store(head + 1, std::memory_order_seq_cst);
    notify_session_append();
}

bool SDCard::append_session_log(const Delta::Cords* cords)
{
    if (!session_stream_enabled_.load(std::memory_order_acquire) ||
        cords == nullptr || cords->data == nullptr || cords->size == 0)
    {
        return false;
    }

    std::size_t idx = 0;
    while (idx < cords->size)
    {
        const uint32_t head = ring_head_.load(std::memory_order_relaxed);
        const uint32_t tail = ring_tail_.load(std::memory_order_acquire);
        if ((head - tail) >= SESSION_RING_CHUNKS)
        {
            return false;
        }

        const uint32_t slot = head % SESSION_RING_CHUNKS;
        const std::size_t space = SESSION_CHUNK_POINTS - partial_count_;
        const std::size_t to_copy = std::min(space, cords->size - idx);

        std::memcpy(&session_chunks_[slot][partial_count_], &cords->data[idx], to_copy * sizeof(Delta::Point));
        partial_count_ += to_copy;
        idx += to_copy;

        if (partial_count_ >= SESSION_CHUNK_POINTS)
        {
            commit_partial_chunk(head);
        }
    }

    if (cords->size > 1 && partial_count_ > 0)
    {
        const uint32_t head = ring_head_.load(std::memory_order_relaxed);
        const uint32_t tail = ring_tail_.load(std::memory_order_acquire);
        if ((head - tail) < SESSION_RING_CHUNKS)
        {
            commit_partial_chunk(head);
        }
    }

    return true;
}

void SDCard::request_session_close()
{
    if (!session_stream_enabled_.exchange(false, std::memory_order_acq_rel))
    {
        return;
    }

    if (partial_count_ > 0)
    {
        const uint32_t head = ring_head_.load(std::memory_order_relaxed);
        const uint32_t tail = ring_tail_.load(std::memory_order_acquire);
        if ((head - tail) < SESSION_RING_CHUNKS)
        {
            commit_partial_chunk(head);
        }
        else
        {
            partial_count_ = 0;
        }
    }

    if (sdCardQueueHandle != nullptr)
    {
        const SdCmdId cmd = SD_CMD_SESSION_CLOSE;
        osMessageQueuePut(sdCardQueueHandle, &cmd, 0, 0);
    }
}

void SDCard::save_track()
{
    if (!track_save_busy_.load(std::memory_order_acquire))
    {
        return;
    }

    if (session_file_open_)
    {
        f_close(&session_file_);
        session_file_open_ = false;
    }

    active_track_id_ = next_track_id_++;
    current_track_.id = active_track_id_;
    active_file_epoch_ = pending_track_epoch_;

    write_track_json(current_track_);

    char session_path[80];
    std::snprintf(
        session_path,
        sizeof(session_path),
        "sessions/%lu_%s.bin",
        static_cast<unsigned long>(active_track_id_),
        pending_session_date_);

    if (f_open(&session_file_, session_path, FA_CREATE_ALWAYS | FA_WRITE) == FR_OK)
    {
        session_file_open_ = true;
        f_sync(&session_file_);
    }

    track_save_busy_.store(false, std::memory_order_release);
    append_session_chunks();
}

void SDCard::save_fastest_lap()
{
    if (!fl_save_busy_.load(std::memory_order_acquire))
    {
        return;
    }

    if (active_track_id_ != 0)
    {
        write_fl_bin(active_track_id_, fl_save_buf_, fl_save_count_);
    }

    fl_save_busy_.store(false, std::memory_order_release);
}

void SDCard::append_session_chunks()
{
    for (;;)
    {
        append_cmd_queued_.store(false, std::memory_order_seq_cst);
        uint32_t t = ring_tail_.load(std::memory_order_relaxed);
        const uint32_t h = ring_head_.load(std::memory_order_seq_cst);
        if (t == h)
        {
            break;
        }

        bool wrote_any = false;
        bool stopped_on_newer_epoch = false;

        while (t != h)
        {
            const uint32_t slot = t % SESSION_RING_CHUNKS;
            const uint32_t chunk_epoch = session_chunk_epochs_[slot];

            if (chunk_epoch > active_file_epoch_)
            {
                stopped_on_newer_epoch = true;
                break;
            }

            if (chunk_epoch == active_file_epoch_ && session_file_open_)
            {
                const std::size_t count = session_chunk_counts_[slot];
                if (count > 0)
                {
                    const UINT btw = static_cast<UINT>(count * sizeof(Delta::Point));
                    UINT bw = 0;
                    f_write(&session_file_, session_chunks_[slot], btw, &bw);
                    wrote_any = true;
                }
            }

            t++;
            ring_tail_.store(t, std::memory_order_release);
        }

        if (wrote_any && session_file_open_)
        {
            f_sync(&session_file_);
        }

        if (stopped_on_newer_epoch)
        {
            break;
        }
    }
}

void SDCard::close_session()
{
    append_session_chunks();
    if (session_file_open_)
    {
        f_close(&session_file_);
        session_file_open_ = false;
    }
}

void SDCard::load_tracks()
{
    DIR tracks_dir{};
    FILINFO fno{};
    uint32_t max_id = 0;

    FRESULT fr = f_findfirst(&tracks_dir, &fno, "tracks", "*.trck");
    while (fr == FR_OK && fno.fname[0] != '\0')
    {
        const char* fname = fno.fname;
        const char* dot = std::strchr(fname, '.');

        if (dot != nullptr)
        {
            std::size_t len = static_cast<std::size_t>(dot - fname);
            char cstring_track_id[32];

            if (len > 0 && len < sizeof(cstring_track_id))
            {
                std::memcpy(cstring_track_id, fname, len);
                cstring_track_id[len] = '\0';
                char* endptr = nullptr;
                unsigned long val = std::strtoul(cstring_track_id, &endptr, 10);
                if (endptr != cstring_track_id && *endptr == '\0')
                {
                    max_id = std::max(max_id, static_cast<uint32_t>(val));
                }
            }
        }

        fr = f_findnext(&tracks_dir, &fno);
    }

    f_closedir(&tracks_dir);
    next_track_id_ = max_id + 1;
}