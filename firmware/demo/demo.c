#include "demo.h"
#include "adc/adc.h"
#include "audio/audio.h"
#include "led/led.h"
#include "fsl_common.h"
#include <math.h>

#define SIXTEENTH 107 /* ms: 140 beats a minute */
#define TWO_PI    6.2831853f

/* semi = semitones from A4, len = sixteenths, wobble = filter sweeps per beat (0 = none) */
typedef struct
{
    int8_t semi, len, wobble;
} step_t;

static const step_t ARP[] = {{0, 1}, {3, 1}, {7, 1}, {12, 1}, {7, 1}, {3, 1}, {0, 1}, {3, 1},
                             {-4, 1}, {0, 1}, {3, 1}, {8, 1}, {3, 1}, {0, 1}, {-4, 1}, {0, 1},
                             {-9, 1}, {-5, 1}, {-2, 1}, {3, 1}, {7, 1}, {3, 1}, {-2, 1}, {-5, 1},
                             {-2, 1}, {2, 1}, {5, 1}, {10, 1}, {5, 1}, {2, 1}, {-2, 1}, {2, 1}};
static const step_t LEAD[] = {{7, 3}, {5, 1}, {3, 2}, {7, 2}, {12, 4}, {10, 2}, {7, 2},
                              {8, 3}, {7, 1}, {3, 2}, {0, 2}, {3, 4}, {5, 4},
                              {7, 2}, {10, 2}, {7, 2}, {5, 2}, {3, 3}, {5, 1}, {7, 4},
                              {5, 2}, {2, 2}, {-2, 2}, {2, 2}, {5, 3}, {7, 1}, {2, 4}};
static const step_t DROP[] = {{-12, 8, 2}, {-12, 4, 4}, {-9, 4, 3}, {-14, 8, 1}, {-14, 4, 4}, {-17, 4, 8},
                              {-12, 4, 2}, {-5, 2, 4}, {-12, 2, 4}, {-7, 4, 3}, {-9, 4, 6}, {-16, 8, 2}, {-14, 8, 8}};
static const step_t RUN[] = {{-12, 1}, {-9, 1}, {-5, 1}, {0, 1}, {-9, 1}, {-5, 1}, {0, 1}, {3, 1},
                             {-5, 1}, {0, 1}, {3, 1}, {7, 1}, {0, 1}, {3, 1}, {7, 1}, {12, 1}, {12, 8}};

/* The filter glides from one opening to the other over the part, unless a step wobbles. */
static void part(int wave, float from, float to, const step_t *s, int n)
{
    static int note = 1000; /* a new number each step, so repeated pitches restart too */
    int total = 0, done = 0;

    SDK_DelayAtLeastUs(150000U, SystemCoreClock); /* let the last tail fade; starts the cycle counter */
    for (int i = 0; i < n; i++)
    {
        total += s[i].len * SIXTEENTH;
    }
    audio_wave(wave);
    for (int i = 0; i < n; i++)
    {
        int ms = s[i].len * SIXTEENTH, t;
        uint32_t start = DWT->CYCCNT; /* timed by the clock, so the tempo holds however long the maths takes */
        note++;
        led_note((s[i].semi + 33) % 12 + 1);
        while ((t = (int)((DWT->CYCCNT - start) / (SystemCoreClock / 1000U))) < ms)
        {
            float vibrato = s[i].len >= 3 && !s[i].wobble ? 0.1f * sinf(TWO_PI * 5.5f * t / 1000.0f) : 0.0f;
            float cut     = s[i].wobble ? 0.55f - 0.3f * cosf(TWO_PI * s[i].wobble * t / (4.0f * SIXTEENTH))
                                        : from + (to - from) * (done + t) / total;
            audio_volume(adc_read(ADC_VOLUME) / 4095.0f);
            audio_cutoff(cut);
            audio_play(t < ms - 15 ? note : 0, 440.0f * powf(2.0f, (s[i].semi + vibrato) / 12.0f));
        }
        done += ms;
    }
}

void demo_play(void)
{
    part(WAVE_SQUARE, 0.35f, 1.0f, ARP, ARRAY_SIZE(ARP));
    part(WAVE_TRIANGLE, 0.9f, 0.9f, LEAD, ARRAY_SIZE(LEAD));
    part(WAVE_SAW, 0.0f, 0.0f, DROP, ARRAY_SIZE(DROP));
    part(WAVE_SQUARE, 0.6f, 1.0f, RUN, ARRAY_SIZE(RUN));
    led_note(0);
}
