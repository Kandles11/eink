/**
 * EPD 2.13" V3 driver for ESP-IDF (Waveshare 2.13inch 250x122, Inland 2.13" from Micro Center)
 * Portrait: 122px wide, 250px tall. Buffer: 4000 bytes.
 */
#ifndef EPD_2IN13_V3_H
#define EPD_2IN13_V3_H

#include <stdint.h>

#define EPD_2IN13_V3_WIDTH    122
#define EPD_2IN13_V3_HEIGHT  250
#define EPD_2IN13_V3_BUF_SIZE 4000u   /* (122/8+1)*250 = 16*250 */

extern int EPD_RST_PIN;
extern int EPD_DC_PIN;
extern int EPD_CS_PIN;
extern int EPD_BUSY_PIN;

void epd_2in13_v3_init(void);
void epd_2in13_v3_clear(void);
void epd_2in13_v3_display(const uint8_t *image);
void epd_2in13_v3_sleep(void);

#endif
