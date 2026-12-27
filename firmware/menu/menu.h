#pragma once
#include <stdbool.h>

/* One setting at a time, on the screen's setting page. The first touch only shows it. Then turn =
 * choose, push = edit, turn = change, push = done; left alone for 3 s = done too. Settings go back
 * to their defaults at power-on (D9). */
void menu_init(void);

bool menu_update(int turned, bool pushed); /* true = touched */
