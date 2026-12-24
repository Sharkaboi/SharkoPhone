#include "menu.h"
#include "audio/audio.h"
#include "fsl_common.h"
#include <stdio.h>

static struct
{
    const char *name, *unit;
    int value, min, max, step;
    void (*apply)(int value);
} ITEM[] = {
    {"Resonance", "%", 0, 0, 100, 5, audio_resonance},
    {"Sub", "%", 0, 0, 100, 5, audio_sub},
    {"Attack", "ms", 0, 0, 500, 10, audio_attack},
    {"Release", "ms", 40, 0, 2000, 20, audio_release},
    {"Vib speed", "Hz", 7, 1, 15, 1, audio_vibrato_speed},
    {"Echo", "%", 0, 0, 100, 5, audio_echo},
    {"Echo time", "ms", 300, 40, ECHO_MAX_MS, 20, audio_echo_time},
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

bool menu_update(int turned, bool pushed)
{
    if (pushed)
    {
        editing = !editing;
    }
    if (turned && editing)
    {
        int v = ITEM[chosen].value + turned * ITEM[chosen].step;
        ITEM[chosen].value = MIN(MAX(v, ITEM[chosen].min), ITEM[chosen].max);
        ITEM[chosen].apply(ITEM[chosen].value);
    }
    else if (turned)
    {
        chosen = ((chosen + turned) % ITEMS + ITEMS) % ITEMS;
    }
    return pushed || turned;
}

const char *menu_line(void)
{
    static char line[17]; /* 16 characters fill the screen's width */
    char value[7];
    snprintf(value, sizeof value, "%d%s", ITEM[chosen].value, ITEM[chosen].unit);
    snprintf(line, sizeof line, "%c%-9s%6s", editing ? '>' : ' ', ITEM[chosen].name, value);
    return line;
}
