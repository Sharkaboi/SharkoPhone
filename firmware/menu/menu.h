#pragma once
#include <stdbool.h>

/* One setting at a time on the screen's bottom line. Turn = choose, push = edit (">" in
 * front), turn = change, push = done. Settings go back to their defaults at power-on (D9). */
void menu_init(void);

/* Returns true when the line changed and the screen needs a redraw. */
bool menu_update(int turned, bool pushed);
const char *menu_line(void);
