#pragma once

#include <cstdint>

namespace app
{

struct GpsEvent {
    // Time
    uint32_t iTOW;        // [ms]
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  min;
    uint8_t  sec;

    // Position
    int32_t  lat;         // [1e-7 deg]
    int32_t  lon;         // [1e-7 deg]
    int32_t  height;      // [mm]
    int32_t  velN;        // [mm/s]
    int32_t  velE;        // [mm/s]
    int32_t  gSpeed;      // [mm/s]
    int32_t  headMot;     // [1e-5 deg]

    // Accuracy
    uint32_t hAcc;        // [mm]
    uint32_t vAcc;        // [mm]
    uint32_t sAcc;        // [mm/s]
    uint32_t headAcc;     // [1e-5 deg]
    uint16_t pDOP;        // [0.01]

    // Status
    uint8_t  fixType;
    uint8_t  numSV;
    bool     fixValid;      // gnssFixOK && !invalidLlh
    bool     dateTimeValid; // validDate && validTime
};

enum class TrackSessionEventType {
    GpsData = 0x00,
    StartSession = 0x01,
};

struct TrackSessionEvent {
    TrackSessionEventType type;
    union {
        GpsEvent gps;
    } data;
};

}