#include "UbxUtility.hpp"
#include <cstdint>
#include <cstring>

namespace app::ubx
{

[[nodiscard]] uint8_t decodeUbxFrame(uint8_t* frame, uint8_t* payload, uint8_t* message_class, uint8_t* message_id, uint16_t* pLen) 
{
    if (frame == nullptr || payload == nullptr)
    {
        return 1;
    }

    constexpr uint8_t SYNC_CHAR_1 = 0xB5;
    constexpr uint8_t SYNC_CHAR_2 = 0x62;
    constexpr uint8_t CLASS_INDEX = 2;
    constexpr uint8_t ID_INDEX = 3;
    constexpr uint16_t PAYLOAD_START_INDEX = 6;
    constexpr uint16_t NAV_PVT_PAYLOAD_LEN = sizeof(UBX_NAV_PVT);

    if (frame[0] != SYNC_CHAR_1 || frame[1] != SYNC_CHAR_2)
    {
        return 1; // invalid sync header
    }

    *message_class = frame[CLASS_INDEX];
    *message_id = frame[ID_INDEX];
    *pLen = (static_cast<uint16_t>(frame[5]) << 8) | frame[4];

    if ((PAYLOAD_START_INDEX + *pLen + 2) > 256)
    {
        return 1; // invalid payload length
    }

    uint8_t ck_a = 0;
    uint8_t ck_b = 0;
    uint16_t payload_end_index = PAYLOAD_START_INDEX + *pLen;

    for (uint16_t i = 2; i < payload_end_index; i++) 
    {
        ck_a += frame[i];
        ck_b += ck_a;
    }

    const uint8_t& frame_ck_a = frame[6 + *pLen];
    const uint8_t& frame_ck_b = frame[7 + *pLen];

    if(ck_a != frame_ck_a || ck_b != frame_ck_b)
    {
        return 1; // checksum not ok
    }

    std::memcpy(payload, &frame[PAYLOAD_START_INDEX], *pLen);

    return 0;
}

uint8_t recieveUbxNavPvt(uint8_t* frame, uint8_t* payload)
{
    uint8_t message_class;
    uint8_t message_id;
    uint16_t pLen;
    uint8_t decodeErr = decodeUbxFrame(frame, payload, &message_class, &message_id, &pLen);

    if(message_class == 0x01 && message_id == 0x07)
    {
        if (pLen != NAV_PVT_PAYLOAD_LEN && decodeErr != 0)
        {
            return 1;
        }
        
        return 0;
    }
}

}