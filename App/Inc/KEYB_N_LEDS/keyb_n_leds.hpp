#pragma once

#include <cstdint>

constexpr uint8_t PHY_BTN_UP = 0;
constexpr uint8_t PHY_BTN_DOWN = 1;
constexpr uint8_t PHY_BTN_OK = 2;
constexpr uint8_t PHY_BTN_BACK = 3;
constexpr uint8_t PHY_BTN_VIEW = 4;
constexpr uint8_t PHY_BTN_FN = 5;

void keyb_n_leds_init();

void keyb_n_leds();
