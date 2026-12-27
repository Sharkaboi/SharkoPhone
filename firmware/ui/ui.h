#pragma once
#include <stdbool.h>

/* The screen's two pages. Home: which sound, which note, and a live picture of the sound.
 * Setting: one name, one big value and a bar, for 3 s after a knob or the menu was touched.
 * One main thing per page, as big as fits: it is read from arm's length. */

/* from, to = the filled part of the bar, 0..1. by_name: the next turn picks another setting, so the
 * name is highlighted; otherwise it changes the value, so that is. */
void ui_setting(const char *name, const char *value, const char *unit, float from, float to, bool by_name);
bool ui_showing(const char *name); /* that setting is on the screen now */
void ui_home(void);                /* back to the home page */

/* Call every pass. note = "" while no key is held; wave = -1 for sounds from the card. */
void ui_poll(const char *sound, int wave, const char *note, int octave);

void ui_live(int x, int y, int w, int h); /* draws the last 16 ms of sound */
