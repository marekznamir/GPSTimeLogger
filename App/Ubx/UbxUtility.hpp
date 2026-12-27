#pragma once

#include "UbxMessages.hpp"

namespace app::ubx
{

uint8_t decodeUbxFrame(uint8_t* frame, uint8_t* payload, uint8_t* message_class, uint8_t* message_id, uint16_t* pLen);

uint8_t recieveUbxNavPvt(uint8_t* frame, uint8_t* payload);

}