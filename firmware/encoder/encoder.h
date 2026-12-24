#pragma once

/* Rotary encoder: A = P0_23, B = P3_14. Its push switch is in buttons/. */
void encoder_init(void);

/* Clicks turned since the last call: clockwise positive. */
int encoder_turned(void);
void encoder_tick(void); /* called every ms */
