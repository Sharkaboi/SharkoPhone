#include "board.h"
#include "app.h"
#include "fsl_debug_console.h"
#include "adc/adc.h"
#include "keys/keys.h"
#include "i2c/i2c.h"
#include "oled/oled.h"
#include "audio/audio.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const NOTE[] = {"--", "C4", "C#4", "D4", "D#4", "E4", "F4", "F#4",
                                   "G4", "G#4", "A4", "A#4", "B4", "C5"};

/* Equal temperament: each key is 2^(1/12) higher than the one before; key 1 = C4.
 * tune shifts every key by a fraction of a semitone. */
static float key_hz(int key, float tune)
{
    return key ? 261.63f * powf(2.0f, (key - 1 + tune) / 12.0f) : 0.0f;
}

/* Knob position 0..1, smoothed over ~80 ms: a turning wiper skips along its track, and
 * each skip read raw would be a jump (a click in loudness, a blip in pitch). */
static float knob(uint32_t channel, float *smoothed)
{
    *smoothed += (adc_read(channel) / 4095.0f - *smoothed) / 80.0f; /* 80 passes of 1 ms */
    return *smoothed;
}

/* D7: ±1 semitone. The middle 5 % is standard pitch (A4 = 440 Hz): no hand can park a
 * knob on exactly half. Past it the pitch rises from 0, never jumps: a knob resting on a
 * jump would flip between two pitches, heard as a second note. */
static float semitones(float pos)
{
    float s = pos * 2.0f - 1.0f;
    float d = fabsf(s) - 0.05f;
    return d > 0.0f ? copysignf(d / 0.95f, s) : 0.0f;
}

static void draw(int key, uint16_t adc, float hz)
{
    char line[17];
    snprintf(line, sizeof line, "%dHz adc %u", (int)hz, adc);

    oled_clear();
    oled_text(0, 0, 1, "Stylophone v1d");
    oled_text((OLED_W - 24 * (int)strlen(NOTE[key])) / 2, 20, 3, NOTE[key]); /* centred, 24 px/char */
    oled_text(0, 56, 1, line);
    oled_show();
}

int main(void)
{
    BOARD_InitHardware();
    adc_init();
    i2c_init();
    audio_init();
    PRINTF("v1d\r\n");
    i2c_scan();
    if (!oled_init())
    {
        PRINTF("No OLED at 0x3C: check GND, VDD, SCK, SDA\r\n");
    }

    int shown  = -1;
    float vol  = 0.0f, tune = 0.5f;
    while (1)
    {
        uint16_t adc;
        int key  = keys_read(&adc);
        float st = semitones(knob(ADC_TUNE, &tune));
        float hz = key_hz(key, st);
        audio_volume(knob(ADC_VOLUME, &vol));
        audio_note(hz); /* every pass, so turning the tune knob bends a held note */

        /* Only on a change: every screen update is a 1 KB I2C burst, whose current pulses
         * leak into the audio through the shared ground (heard as crackle). */
        if (key != shown)
        {
            shown = key;
            draw(key, adc, hz);
            PRINTF("%s\t%d Hz\tadc %u\tvol %d\ttune %d cents\r\n", NOTE[key], (int)hz, adc,
                   (int)(vol * 4095.0f), (int)(st * 100.0f));
        }
        oled_poll();                                /* the screen, a piece at a time */
        SDK_DelayAtLeastUs(1000U, SystemCoreClock); /* read 1000 times a second */
    }
}
