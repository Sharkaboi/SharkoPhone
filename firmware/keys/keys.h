#pragma once
#include <stdint.h>

#define KEY_NONE 0 /* keys are 1..13 = C4..C5 */

int keys_read(void);          /* the key under the stylus */
void keys_tick(uint16_t adc); /* called every ms with the stylus's voltage */
