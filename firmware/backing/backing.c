#include "backing.h"
#include "audio/audio.h"
#include "samples/samples.h"
#include "touch/touch.h"
#include "fsl_common.h"
#include <math.h>

/* A bar of 16 steps: 1 2 3 = that note of the three, * = all three, - = keep sounding,
 * . = silence. Notes are semitones above C3. */
typedef struct
{
    int8_t note[3];
    const char *bar;
} pattern_t;

static const int8_t CHORD[PADS][3] = {{0, 4, 7}, {2, 5, 9}, {5, 9, 12}, {7, 11, 14}, {9, 12, 16}};
static const char *const STYLE[]   = {"*---------------", "1-.1-.1.3-.1-.1.", "1-2-3-2-1-2-3-2-", "*..*..*...*.*..."};
static const pattern_t LOOP[PADS]  = {
    {{0, 7, 12}, "*---------------"},  /* drone */
    {{0, 7, 10}, "1-.1-.2.1-.3-.2."},  /* bass line */
    {{0, 12, 7}, "1.2.1.2.1.2.3.2."},  /* octave bass */
    {{12, 16, 19}, "1-2-3-2-1-2-3-2-"}, /* arpeggio */
    {{0, 4, 7}, "*..*..*...*.*..."},   /* chords */
};

static int mode;
static uint32_t step_cycles; /* length of a sixteenth */

void backing_mode(int m)
{
    mode = m;
}

void backing_tempo(int bpm)
{
    step_cycles = SystemCoreClock / bpm * 15U; /* 60 s / 4 sixteenths per beat */
}

void backing_update(unsigned held)
{
    static unsigned was;
    static int pad, step;
    static uint32_t since; /* when this step began */
    static char now = '.';

    unsigned pressed = held & ~was;
    if (pressed || !(held >> pad & 1U)) /* the newest pad plays; let go of it and another held one takes over */
    {
        for (pad = 0; pad < PADS - 1 && !((pressed ? pressed : held) >> pad & 1U); pad++)
        {
        }
    }
    if (held && !was) /* the first pad starts the bar; changing pads keeps the beat */
    {
        step  = 0;
        since = DWT->CYCCNT;
    }
    else if (DWT->CYCCNT - since >= step_cycles)
    {
        step = (step + 1) % 16;
        since += step_cycles;
    }
    was = held;

    static int track = -1;
    int style        = mode == PADS_TRACKS ? PADS_DRONE : mode;
    if (mode == PADS_TRACKS && samples_have_tracks())
    {
        track = !pressed ? track : pad == track ? -1 : pad;
        held  = 0U; /* no chords */
    }
    else
    {
        track = -1;
    }
    samples_track(track);

    const int8_t *note = mode == PADS_LOOPS ? LOOP[pad].note : CHORD[pad];
    char sign          = (mode == PADS_LOOPS ? LOOP[pad].bar : STYLE[style])[step];
    now                = !held ? '.' : sign != '-' ? sign : now;
    for (int i = 0; i < 3; i++)
    {
        bool on = now == '*' || now == '1' + i;
        audio_backing(i, on ? 130.81f * powf(2.0f, note[i] / 12.0f) : 0.0f, now == '*' ? 0.35f : 0.7f);
    }
}
