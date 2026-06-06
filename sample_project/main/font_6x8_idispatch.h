/**
 * 6x8 raster font from idispatch/raster-fonts.
 * Index by ASCII: glyph for 'c' is at &console_font_6x8[(unsigned char)c * 8].
 */
#ifndef FONT_6X8_IDISPATCH_H
#define FONT_6X8_IDISPATCH_H

#include <stdint.h>

#define FONT_W 6
#define FONT_H 8

extern const uint8_t console_font_6x8[];

#endif
