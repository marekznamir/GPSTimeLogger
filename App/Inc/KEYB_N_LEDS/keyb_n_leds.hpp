#pragma once

#include <cstdint>

constexpr uint8_t BTN_UP = 0;
constexpr uint8_t BTN_DOWN = 1;
constexpr uint8_t BTN_OK = 2;
constexpr uint8_t BTN_BACK = 3;
constexpr uint8_t BTN_VIEW = 4;
constexpr uint8_t BTN_FN = 5;

void keyb_n_leds_init();

void keyb_n_leds();
