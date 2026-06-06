/**
 * EPD 2.9" V2 driver for ESP-IDF (Waveshare 2.9inch 296x128, same as Inland V3)
 * Portrait: 128px wide, 296px tall. Buffer: 4736 bytes.
 */
#ifndef EPD_2IN9_V2_H
#define EPD_2IN9_V2_H

#include <stdint.h>

#define EPD_2IN9_V2_WIDTH   128
#define EPD_2IN9_V2_HEIGHT  296
#define EPD_2IN9_V2_BUF_SIZE 4736u

/** Pin config - change in epd_2in9_v2.c or via Kconfig if you add it */
extern int EPD_RST_PIN;
extern int EPD_DC_PIN;
extern int EPD_CS_PIN;
extern int EPD_BUSY_PIN;

/** Call once at startup (initializes SPI and GPIO). */
void epd_2in9_v2_init(void);

/** Clear display to white. */
void epd_2in9_v2_clear(void);

/** Send buffer to display and refresh. Buffer is 4736 bytes (1=white, 0=black). */
void epd_2in9_v2_display(const uint8_t *image);

/** Enter low-power sleep. Call init again before next use. */
void epd_2in9_v2_sleep(void);

#endif
