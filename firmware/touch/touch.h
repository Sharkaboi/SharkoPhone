#pragma once
#include <stdbool.h>

/* Five touch pads on an MPR121 board (0x5A), sharing the OLED's I2C bus. */
#define PADS 5

bool touch_init(void);     /* false = no board found */
unsigned touch_read(void); /* bit 0..4 set = that pad is held */

/* How far each pad's reading has dropped from its untouched level: held from TOUCH_ON until it
 * falls below TOUCH_OFF. Measured through a 0.6 mm skin: a press 30-64, a finger hovering just
 * above up to 14, nothing near -2 +- 4. */
#define TOUCH_ON  20
#define TOUCH_OFF 13
bool touch_strength(int drop[PADS]);
