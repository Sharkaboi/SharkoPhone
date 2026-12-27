#pragma once
#include <stdbool.h>
#include <stdint.h>

/* 0.96" SSD1306 OLED, 128 x 64 pixels, I2C address 0x3C.
 * Draw into memory with the functions below, then oled_show() sends it all. */
#define OLED_W 128
#define OLED_H 64

bool oled_init(void); /* false = nothing answered at 0x3C */
void oled_clear(void);
void oled_pixel(int x, int y, bool on);
enum { SMALL, BIG }; /* capitals 13 and 24 pixels tall = 2.2 and 4 mm */
int oled_text(int size, int x, int y, const char *s); /* returns where the text ends */
void oled_flip(int x, int y, int w, int h); /* on <-> off: on black a filled box, over text a highlight */
#define OLED_BYTES (OLED_W * OLED_H / 8)
uint8_t *oled_frame(void);                                /* that memory, to fill with a ready-made screen */
void oled_show(void);                                     /* queue the frame to send, if it changed */
bool oled_busy(void);                                     /* still sending */
void oled_poll(void); /* call every pass: starts the next piece of a queued frame */
