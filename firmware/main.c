#include "board.h"
#include "app.h"
#include "fsl_debug_console.h"
#include "adc/adc.h"
#include "keys/keys.h"
#include "i2c/i2c.h"
#include "oled/oled.h"
#include "audio/audio.h"
#include "buttons/buttons.h"
#include "demo/demo.h"
#include "led/led.h"
#include "encoder/encoder.h"
#include "menu/menu.h"
#include "touch/touch.h"
#include "backing/backing.h"
#include "samples/samples.h"
#include "usb/usb_mode.h"
#include "screensaver/screensaver.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const LETTER[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* Keys 1..13 are C4..C5, moved by the octave buttons; "--" for no key. */
static void note_name(char *s, int key, int octave)
{
    if (key)
    {
        snprintf(s, 5, "%s%d", LETTER[(key - 1) % 12], 4 + octave + (key - 1) / 12);
    }
    else
    {
        strcpy(s, "--");
    }
}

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

static const char *const WAVE[] = {"square", "saw", "triangle", "sine"};

static void draw(const char *name, const char *title)
{
    oled_clear();
    oled_text(0, 0, 1, title);
    oled_text((OLED_W - 24 * (int)strlen(name)) / 2, 20, 3, name); /* centred, 24 px/char */
    oled_text(0, 56, 1, menu_line());
    oled_show();
}

int main(void)
{
    BOARD_InitHardware();
    adc_init();
    buttons_init();
    led_init();
    i2c_init();
    i2c_recover(); /* a reset mid-transfer (SW1, flashing) leaves the OLED holding SDA */
    PRINTF("v2\r\n");
    /* Before the audio starts: with the audio interrupt cutting in, the scan's empty test
     * transfers failed on every boot and left the bus unusable until the next recovery. */
    i2c_scan();
    if (!oled_init())
    {
        PRINTF("No OLED at 0x3C: check GND, VDD, SCK, SDA\r\n");
    }
    bool pads = touch_init();
    PRINTF("Touch board: %s\r\n", pads ? "found" : "none");
    audio_init();
    encoder_init();
    menu_init();

    int shown = -1, shown_octave = 0, octave = 0, wave = WAVE_SQUARE;
    const char *shown_title = NULL;
    bool sampling = false;
    float vol = 0.0f, tune = 0.5f, cut = 1.0f, vib = 0.0f;
    while (1)
    {
        uint16_t adc;
        int key          = keys_read(&adc);
        unsigned pressed = buttons_pressed();
        if (pressed & BTN_OCT_DOWN)
        {
            octave = MAX(octave - 1, -2); /* D11: ±2 octaves */
        }
        if (pressed & BTN_OCT_UP)
        {
            octave = MIN(octave + 1, 2);
        }
        if (pressed & BTN_MODE)
        {
            sampling = !sampling;
        }
        bool clips = !usb_copying() && samples_poll() && sampling; /* without a card: tones (D2) */
        if (pressed & BTN_SOUND && clips)
        {
            samples_next_bank();
            shown = -1;
        }
        else if (pressed & BTN_SOUND)
        {
            wave = (wave + 1) % WAVES;
            audio_wave(wave);
        }
        if (pressed & BTN_DEMO)
        {
            demo_play();
            audio_wave(wave);
        }

        bool menu_changed = menu_update(encoder_turned(), pressed & BTN_PUSH);
        if (pressed & BTN_SCREEN)
        {
            screensaver_toggle(!usb_copying());
            shown = -1;
        }

        float st = semitones(knob(ADC_TUNE, &tune));
        float hz = key_hz(key, st + 12.0f * octave);
        audio_volume(knob(ADC_VOLUME, &vol));
        audio_cutoff(knob(ADC_CUTOFF, &cut));
        audio_vibrato(knob(ADC_VIBRATO, &vib));
        /* Each key in each octave is its own note: changing either starts a new one, while
         * the tune knob only bends the held note. */
        audio_play(key && !clips ? key + 13 * (octave + 2) : 0, hz);
        samples_play(clips ? key : 0, st + 12.0f * octave);
        const char *title = usb_copying() ? "card on USB" : clips ? samples_bank() : sampling ? "no SD sounds" : WAVE[wave];

        /* Only on a change: every screen update is a 1 KB I2C burst, whose current pulses
         * leak into the audio through the shared ground (heard as crackle). */
        if (key != shown || octave != shown_octave || title != shown_title || menu_changed)
        {
            if (screensaver_on() && (menu_changed || (shown_title && title != shown_title)))
            {
                screensaver_toggle(false); /* a setting was touched: show it */
            }
            char name[5];
            shown        = key;
            shown_octave = octave;
            shown_title  = title;
            note_name(name, key, octave);
            if (!screensaver_on())
            {
                draw(name, title);
            }
            led_note(key);
            PRINTF("%s\t%s\tadc %u\r\n", name, title, adc); /* short: 0.09 ms a letter, while clips stream */
        }
        static unsigned pass, held;
        if (pads && ++pass % 10 == 0) /* about 100 times a second */
        {
            held = touch_read();
        }
        backing_update(held);
        oled_poll();                                /* the screen, a piece at a time */
        screensaver_poll(!usb_copying());
        SDK_DelayAtLeastUs(1000U, SystemCoreClock); /* read 1000 times a second */
    }
}
