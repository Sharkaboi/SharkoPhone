#pragma once

/* Stylus, knobs, buttons and encoder, read 1000 times a second by a timer interrupt, so that a
 * busy screen or card can't make them late (LEARNING #49). */
void inputs_init(void);
void inputs_wait(void); /* sleep until the next reading */

enum { KNOB_VOLUME, KNOB_TUNE, KNOB_CUTOFF, KNOB_VIBRATO, KNOBS };
float knob(int which); /* its position, 0..1 */
