/* u8g2_d_memory.c */
/* Trimmed to UC1698 240x160 full-buffer memory allocator for GPSTimeLogger */

#include "u8g2.h"

uint8_t *u8g2_m_30_20_f(uint8_t *page_cnt)
{
  #ifdef U8G2_USE_DYNAMIC_ALLOC
  *page_cnt = 20;
  return 0;
  #else
  static uint8_t buf[4800];
  *page_cnt = 20;
  return buf;
  #endif
}
