#include "screensaver.h"
#include "oled/oled.h"
#include "audio/audio.h"
#include "sd/sd.h"
#include "fsl_common.h"
#include <stdio.h>
#include <stdlib.h>

#define FOLDER "/STYLO/SCREENSAVER/FILMS"

static enum { OFF, FILM, SOUND } showing;
static FIL film;

/* A film is a list of screens: 2 bytes = how long it stays in ms, then 1 KB just as the panel
 * wants it. Nothing to unpack: one screen is about 1 ms of reading. */
static bool next_screen(uint16_t *ms)
{
    UINT n = 0U;
    if (f_eof(&film))
    {
        f_lseek(&film, 0U);
    }
    return f_read(&film, ms, sizeof *ms, &n) == FR_OK && f_read(&film, oled_frame(), OLED_BYTES, &n) == FR_OK &&
           n == OLED_BYTES;
}

/* The last 8 ms of sound, starting where it rises through zero so that a note stands still. */
static void draw_sound(void)
{
    static int16_t sound[AUDIO_RECENT];
    int start = 1, peak = 1;
    audio_recent(sound);
    for (int i = 0; i < AUDIO_RECENT; i++)
    {
        peak = MAX(peak, abs(sound[i]));
    }
    while (start < AUDIO_RECENT - OLED_W && !(sound[start - 1] < 0 && sound[start] >= 0))
    {
        start++;
    }
    oled_clear();
    for (int x = 0, was = OLED_H / 2; x < OLED_W; x++)
    {
        int y = OLED_H / 2 - sound[start + x] * (OLED_H / 2 - 2) / peak;
        for (int dot = MIN(y, was); dot <= MAX(y, was); dot++)
        {
            oled_pixel(x, dot, true);
        }
        was = y;
    }
}

void screensaver_toggle(bool card)
{
    static int choice;
    static FILINFO info;
    static char path[sizeof FOLDER + sizeof info.fname];

    if (showing)
    {
        showing = OFF;
        return;
    }
    bool exists = card && sd_entry(FOLDER, ".flm", choice, &info);
    snprintf(path, sizeof path, FOLDER "/%s", info.fname);
    showing = exists && f_open(&film, path, FA_READ) == FR_OK ? FILM : SOUND;
    choice  = exists ? choice + 1 : 0;
}

bool screensaver_on(void)
{
    return showing != OFF;
}

void screensaver_poll(bool card)
{
    static uint32_t since;
    static uint16_t ms;

    if (showing == OFF || oled_busy() || DWT->CYCCNT - since < ms * (SystemCoreClock / 1000U)) /* CYCCNT counts clock cycles */
    {
        return;
    }
    since = DWT->CYCCNT;
    if (showing == FILM && !(card && next_screen(&ms))) /* pulled out, or lent to the computer */
    {
        showing = SOUND;
    }
    if (showing == SOUND)
    {
        draw_sound();
        ms = 66U;
    }
    oled_show();
}
