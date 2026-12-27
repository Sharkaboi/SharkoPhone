#pragma GCC optimize("O2") /* redrawn 20 times a second while playing */
#include "ui.h"
#include "audio/audio.h"
#include "oled/oled.h"
#include "fsl_common.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FPS      20
#define SETTING  (3 * FPS) /* pictures: how long a setting stays */
#define LINGER   (FPS)     /* ... and a note after the lift, so that fast playing doesn't flicker */
#define NOTE_W   58

static struct
{
    char name[17], value[8], unit[8];
    float from, to;
    bool by_name;
} setting;
static int setting_left;

void ui_setting(const char *name, const char *value, const char *unit, float from, float to, bool by_name)
{
    snprintf(setting.name, sizeof setting.name, "%s", name);
    snprintf(setting.value, sizeof setting.value, "%s", value);
    snprintf(setting.unit, sizeof setting.unit, "%s", unit);
    setting.from    = from;
    setting.to      = to;
    setting.by_name = by_name;
    setting_left    = SETTING;
}

bool ui_showing(const char *name)
{
    return setting_left > 0 && strcmp(setting.name, name) == 0;
}

void ui_home(void)
{
    setting_left = 0;
}

static void draw_setting(void)
{
    int name_end  = oled_text(SMALL, 5, 1, setting.name);
    int value_end = oled_text(SMALL, oled_text(BIG, 5, 23, setting.value) + 3, 33, setting.unit);
    if (setting.by_name)
    {
        oled_flip(0, 0, name_end + 4, 21);
    }
    else
    {
        oled_flip(0, 22, value_end + 4, 33);
    }
    int x = (int)(setting.from * (OLED_W - 4)), w = (int)(setting.to * (OLED_W - 4)) - x;
    oled_flip(0, 56, OLED_W, 8); /* the bar: a box, hollowed out, then filled */
    oled_flip(1, 57, OLED_W - 2, 6);
    oled_flip(2 + x, 58, MAX(w, 2), 4);
}

/* One dot per column, joined up: height -1..1 at x. */
static void plot(int x, int y, int h, float value, bool first)
{
    static int was;
    int now = y + (int)((1.0f - value) * 0.5f * (h - 2) + 0.5f);
    for (int i = MIN(now, first ? now : was); i <= MAX(now, first ? now : was); i++)
    {
        oled_pixel(x, i, true); /* 2 x 2 dots: a line this thick reads from the seat */
        oled_pixel(x + 1, i, true);
        oled_pixel(x, i + 1, true);
        oled_pixel(x + 1, i + 1, true);
    }
    was = now;
}

/* Starts where the sound rises through zero, so that a note stands still. As tall as fits;
 * a fading sound shrinks. */
void ui_live(int x, int y, int w, int h)
{
    static int16_t sound[AUDIO_RECENT];
    static float loud;
    int start = 1, peak = 1;
    const int shown = AUDIO_RECENT / 2;

    audio_recent(sound);
    for (int i = 0; i < AUDIO_RECENT; i++)
    {
        peak = MAX(peak, abs(sound[i]));
    }
    loud = MAX(MAX((float)peak, loud * 0.9f), 8.0f);
    while (start < AUDIO_RECENT - shown && !(sound[start - 1] < 0 && sound[start] >= 0))
    {
        start++;
    }
    for (int i = 0; i < w - 1; i++)
    {
        plot(x + i, y, h, sound[start + i * shown / w] / loud, i == 0);
    }
}

/* At rest: two periods of the chosen wave, or the bars of a recording. */
static void draw_shape(int wave)
{
    for (int x = 0; x < OLED_W - 1; x++)
    {
        float t = fmodf(x / 63.5f + 0.001f, 1.0f); /* 0..1 along one period */
        switch (wave)
        {
            case WAVE_SQUARE:
                plot(x, 28, 30, t < 0.5f ? 1.0f : -1.0f, x == 0);
                break;
            case WAVE_SAW:
                plot(x, 28, 30, 1.0f - 2.0f * t, x == 0);
                break;
            case WAVE_TRIANGLE:
                plot(x, 28, 30, 1.0f - 4.0f * fabsf(t - 0.5f), x == 0);
                break;
            case WAVE_SINE:
                plot(x, 28, 30, sinf(6.2832f * t), x == 0);
                break;
            default:
                if (x % 6 == 0)
                {
                    int h = 4 + (int)(28.0f * fabsf(sinf(x * 0.13f) * sinf(x * 0.047f + 0.5f)));
                    oled_flip(x, 43 - h / 2, 4, h);
                }
        }
    }
}

static void draw_home(const char *sound, int wave, const char *note, int octave)
{
    static char last[5];
    static int note_left;

    if (*note)
    {
        snprintf(last, sizeof last, "%s", note);
        note_left = LINGER;
    }
    oled_text(SMALL, 0, 1, sound);
    if (octave)
    {
        char s[4];
        snprintf(s, sizeof s, "%+d", octave);
        oled_text(SMALL, 106, 1, s);
        oled_flip(102, 0, 26, 19);
    }
    if (note_left > 0)
    {
        note_left--;
        oled_text(BIG, 0, 30, last);
        ui_live(NOTE_W, 26, OLED_W - NOTE_W, 36);
    }
    else
    {
        draw_shape(wave);
    }
}

void ui_poll(const char *sound, int wave, const char *note, int octave)
{
    static uint32_t since;

    if (oled_busy() || DWT->CYCCNT - since < SystemCoreClock / FPS) /* CYCCNT counts clock cycles */
    {
        return;
    }
    since = DWT->CYCCNT;
    oled_clear();
    if (setting_left > 0)
    {
        setting_left--;
        draw_setting();
    }
    else
    {
        draw_home(sound, wave, note, octave);
    }
    oled_show();
}
