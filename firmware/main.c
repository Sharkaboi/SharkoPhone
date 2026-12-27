#include "board.h"
#include "app.h"
#include "fsl_debug_console.h"
#include "keys/keys.h"
#include "i2c/i2c.h"
#include "oled/oled.h"
#include "audio/audio.h"
#include "buttons/buttons.h"
#include "inputs/inputs.h"
#include "demo/demo.h"
#include "led/led.h"
#include "encoder/encoder.h"
#include "menu/menu.h"
#include "touch/touch.h"
#include "backing/backing.h"
#include "samples/samples.h"
#include "usb/usb_mode.h"
#include "screensaver/screensaver.h"
#include "ui/ui.h"
#include <math.h>
#include <stdio.h>

static const char *const LETTER[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* Keys 1..13 are C4..C5, moved by the octave buttons; nothing for no key. */
static const char *note_name(int key, int octave)
{
    static char s[5];
    snprintf(s, sizeof s, key ? "%s%d" : "", LETTER[(key + 11) % 12], 4 + octave + (key - 1) / 12);
    return s;
}

/* Equal temperament: each key is 2^(1/12) higher than the one before; key 1 = C4.
 * tune shifts every key by a fraction of a semitone. */
static float key_hz(int key, float tune)
{
    return key ? 261.63f * powf(2.0f, (key - 1 + tune) / 12.0f) : 0.0f;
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

static const char *const WAVE[] = {"Square", "Saw", "Triangle", "Sine"};

/* A turned knob shows its value: 2 % brings the page up, then every percent counts. */
static void show_knobs(bool hidden)
{
    static const char *const NAME[] = {"Volume", "Tuning", "Cutoff", "Vibrato"}; /* in the order of KNOB_... */
    static float shown[KNOBS];
    for (int k = 0; k < KNOBS; k++)
    {
        float pos = knob(k), from = 0.0f, to = pos;
        const char *unit = "%";
        char value[8];
        if (fabsf(pos - shown[k]) < (ui_showing(NAME[k]) ? 0.005f : 0.02f))
        {
            continue;
        }
        shown[k] = pos;
        if (hidden)
        {
            continue;
        }
        snprintf(value, sizeof value, "%d", (int)(pos * 100.0f + 0.5f));
        if (k == KNOB_TUNE)
        {
            int cents = (int)(semitones(pos) * 100.0f);
            from      = MIN(pos, 0.5f);
            to        = MAX(pos, 0.5f);
            unit      = cents ? "cents" : "";
            snprintf(value, sizeof value, cents ? "%+d" : "in tune", cents);
        }
        ui_setting(NAME[k], value, unit, from, to, false);
    }
}

int main(void)
{
    BOARD_InitHardware();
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
    inputs_init();
    menu_init();

    int shown = -1, octave = 0, wave = WAVE_SQUARE, passes = 0;
    bool sampling = false;
    while (1)
    {
        int key          = keys_read();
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
        }
        else if (pressed & BTN_SOUND)
        {
            wave = (wave + 1) % WAVES;
            audio_wave(wave);
        }
        if (pressed & BTN_DEMO)
        {
            demo_play();
            buttons_pressed(); /* forget what was pressed meanwhile */
            audio_wave(wave);
        }

        bool touched = menu_update(encoder_turned(), pressed & BTN_PUSH);
        if (pressed & (BTN_MODE | BTN_SOUND | BTN_OCT_DOWN | BTN_OCT_UP))
        {
            ui_home();
            touched |= (pressed & (BTN_MODE | BTN_SOUND)) != 0U;
        }
        if (pressed & BTN_SCREEN || (touched && screensaver_on())) /* a setting was touched: show it */
        {
            screensaver_toggle(!usb_copying());
        }

        float st = semitones(knob(KNOB_TUNE));
        float hz = key_hz(key, st + 12.0f * octave);
        audio_volume(knob(KNOB_VOLUME));
        audio_cutoff(knob(KNOB_CUTOFF));
        audio_vibrato(knob(KNOB_VIBRATO));
        /* Each key in each octave is its own note: changing either starts a new one, while
         * the tune knob only bends the held note. */
        audio_play(key && !clips ? key + 13 * (octave + 2) : 0, hz);
        samples_play(clips ? key : 0, st + 12.0f * octave);
        show_knobs(screensaver_on() || passes < 1000); /* at power-on the readings still settle */
        passes = MIN(passes + 1, 1000);
        if (!screensaver_on())
        {
            const char *sound = usb_copying() ? "Card on USB" : clips ? samples_bank() : sampling ? "No card" : WAVE[wave];
            ui_poll(sound, clips || usb_copying() ? -1 : wave, note_name(key, octave), octave);
        }
        if (key != shown)
        {
            shown = key;
            led_note(key);
        }
        static unsigned pass, held;
        if (pads && ++pass >= 10 && !i2c_busy()) /* about 100 times a second */
        {
            pass = 0;
            held = touch_read();
        }
        backing_update(held);
        oled_poll();                                /* the screen, a piece at a time */
        screensaver_poll(!usb_copying());
        inputs_wait();
    }
}
