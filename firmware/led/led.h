#pragma once

/* The board's RGB LED (D13), no wiring. */
void led_init(void);

/* Light the colour of key 1..13's note letter (DECISIONS D12); 0 = off. */
void led_note(int key);
