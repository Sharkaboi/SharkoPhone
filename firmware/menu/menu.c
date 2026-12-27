#include "menu.h"
#include "audio/audio.h"
#include "backing/backing.h"
#include "ui/ui.h"
#include "usb/usb_mode.h"
#include "fsl_common.h"
#include <stdio.h>

static const char *const PAD_MODE[] = {"drone", "bass", "arp", "stabs", "loops", "tracks"};
static const char *const USB_MODE[] = {"synth", "copy"};

static struct
{
    const char *name, *unit;
    int value, min, max, step;
    void (*apply)(int value);
    const char *const *names; /* shown instead of the number */
} ITEM[] = {
    {"Resonance", "%", 0, 0, 100, 5, audio_resonance},
    {"Sub bass", "%", 0, 0, 100, 5, audio_sub},
    {"Attack", "ms", 0, 0, 500, 10, audio_attack},
    {"Release", "ms", 40, 0, 2000, 20, audio_release},
    {"Vibrato speed", "Hz", 7, 1, 15, 1, audio_vibrato_speed},
    {"Echo", "%", 0, 0, 100, 5, audio_echo},
    {"Echo time", "ms", 300, 40, ECHO_MAX_MS, 20, audio_echo_time},
    {"Pads", "", PADS_TRACKS, 0, PADS_MODES - 1, 1, backing_mode, PAD_MODE},
    {"Pad level", "%", 60, 0, 100, 5, audio_backing_level},
    {"Tempo", "bpm", 110, 60, 180, 5, backing_tempo},
    {"USB", "", USB_SYNTH, USB_SYNTH, USB_COPY, 1, usb_mode, USB_MODE},
};
#define ITEMS ((int)ARRAY_SIZE(ITEM))

static int chosen;
static bool editing;

void menu_init(void)
{
    for (int i = 0; i < ITEMS; i++)
    {
        ITEM[i].apply(ITEM[i].value);
    }
}

static void show(void)
{
    char number[8];
    int v = ITEM[chosen].value, from = 0, to = v - ITEM[chosen].min, all = ITEM[chosen].max - ITEM[chosen].min;
    if (ITEM[chosen].names) /* the bar has a part for each: fill this one */
    {
        from = to++;
        all++;
    }
    snprintf(number, sizeof number, "%d", v);
    ui_setting(ITEM[chosen].name, ITEM[chosen].names ? ITEM[chosen].names[v] : number, ITEM[chosen].unit,
               (float)from / all, (float)to / all, !editing);
}

bool menu_update(int turned, bool pushed)
{
    if (!turned && !pushed)
    {
        return false;
    }
    if (!ui_showing(ITEM[chosen].name))
    {
        editing = false;
    }
    else if (pushed)
    {
        editing = !editing;
    }
    else if (editing)
    {
        int v = ITEM[chosen].value + turned * ITEM[chosen].step;
        ITEM[chosen].value = MIN(MAX(v, ITEM[chosen].min), ITEM[chosen].max);
        ITEM[chosen].apply(ITEM[chosen].value);
    }
    else
    {
        chosen = ((chosen + turned) % ITEMS + ITEMS) % ITEMS;
    }
    show();
    return true;
}
