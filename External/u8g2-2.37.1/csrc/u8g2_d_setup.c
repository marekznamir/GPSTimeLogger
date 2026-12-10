/* u8g2_d_setup.c */
/* Trimmed to UC1698 240x160 full-buffer driver for GPSTimeLogger */

#include "u8g2.h"

/* uc1698 f */
void u8g2_Setup_uc1698_240x160_f(u8g2_t *u8g2, const u8g2_cb_t *rotation, u8x8_msg_cb byte_cb, u8x8_msg_cb gpio_and_delay_cb)
{
  uint8_t tile_buf_height;
  uint8_t *buf;
  u8g2_SetupDisplay(u8g2, u8x8_d_uc1698_240x160, u8x8_cad_001, byte_cb, gpio_and_delay_cb);
  buf = u8g2_m_30_20_f(&tile_buf_height);
  u8g2_SetupBuffer(u8g2, buf, tile_buf_height, u8g2_ll_hvline_horizontal_right_lsb, rotation);
}
