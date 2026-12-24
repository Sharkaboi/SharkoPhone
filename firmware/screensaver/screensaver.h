#pragma once
#include <stdbool.h>

/* The films on the card (made from GIFs by tools/films.py or the web page), then a live picture
 * of the sound: all there is without a card. Each time it is turned on, the next one shows. */
void screensaver_toggle(bool card); /* card = it may be read */
bool screensaver_on(void);
void screensaver_poll(bool card); /* call every pass */
