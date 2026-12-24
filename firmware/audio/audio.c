/* The rest of the debug build is unoptimised for easy stepping; this file has a deadline. */
#pragma GCC optimize("O2")
#include "audio.h"
#include "samples/samples.h"
#include "usb/usb_mode.h"
#include "board.h"
#include "fsl_sai.h"
#include "fsl_port.h"
#include <math.h>
#include <string.h>

/* Loudness, out of 32768 = full scale. The DAC's full scale is ~0.9 V rms and the PAM8403
 * amplifies ~16x, so the speaker gets P = V^2 / R:
 *   2048 (1/16)  → 0.9 V rms  → ~0.1 W   (clearly loud)
 *   512  (1/64)  → 0.22 V rms → ~6 mW    (soft)
 *   128  (1/256) → 0.06 V rms → ~0.4 mW  (cone moves, barely audible: a bare small
 *                                         speaker hardly radiates low notes)
 * The volume knob scales below this cap. 2048 is too loud for IEMs on the DAC jack. */
#define LEVEL_MAX 2048

/* Envelope: each sample the level closes a fixed fraction of its gap to the target, so it
 * swells and fades along smooth curves (LEARNING #35). Fraction = 1 / (time constant in
 * samples). */
#define FRACTION(ms) (1000.0f / ((ms) * (float)AUDIO_RATE))
static volatile float attack = 1.0f, release = 1.0f;

static int16_t sine[256];                   /* one cycle of a sine wave */
static volatile int32_t volume = LEVEL_MAX; /* level a held note swells to */
static volatile int wave;                   /* WAVE_SQUARE = 0: the classic Stylophone buzz */

/* D5: two voices. A new note starts on the other voice while the last one fades out, so
 * its tail overlaps instead of being cut off. Three more play the pads' backing. */
#define MELODY 2
#define VOICES (MELODY + 3)
static struct
{
    volatile uint32_t step; /* cycle fraction per sample, in 2^32ths: the pitch */
    volatile int note;      /* which note it plays; 0 = none (fading or silent) */
    volatile float share;   /* of the volume knob's level */
    uint32_t phase, sub_phase;
    float level;
} voice[VOICES] = {{.share = 1.0f}, {.share = 1.0f}};
static int current; /* the voice playing the held note */

/* Filter coefficients, set from the cutoff knob (audio_cutoff). Start fully open. */
static volatile float fa1 = 1.0f, fa2, fa3;
static float damping = 1.41421356f;  /* 1/Q: 1.41 = no peak at the cutoff, 0.2 = a tall one */
static volatile float drive = 1.0f;  /* turns the input down as the peak grows, or it would clip */
static volatile float sub;           /* sub-oscillator level */

/* Echo: a ring of the last 0.6 s of sound (38 KB), in the chip's separate 96 KB of RAM. Stored
 * 8x louder than it plays, so quiet notes keep their detail in 16 bits. */
#define ECHO_LEN    (ECHO_MAX_MS * AUDIO_RATE / 1000 + 2)
#define ECHO_REPEAT 0.45f /* each repeat is 7 dB quieter than the one before */
static int16_t *const echo = (int16_t *)0x04000000;
static volatile float echo_mix, echo_delay; /* loudness, and distance back in samples */

/* Vibrato: a slow sine that bends every note's pitch up and down (LEARNING #38). */
static volatile float vibrato;       /* largest bend, as a fraction of the pitch */
static volatile uint32_t vibrato_step; /* its speed */

void audio_init(void)
{
    sai_transceiver_t cfg;

    memset(echo, 0, ECHO_LEN * sizeof *echo); /* the start-up code only clears the main RAM */
    for (int i = 0; i < 256; i++)
    {
        sine[i] = (int16_t)(32767.0f * sinf(2.0f * 3.14159265f * i / 256.0f));
    }

    /* Pins: route P3_16, P3_17, P2_8 to SAI1 (pin function 10). */
    CLOCK_EnableClock(kCLOCK_Port2);
    CLOCK_EnableClock(kCLOCK_Port3);
    PORT_SetPinMux(PORT3, 16U, kPORT_MuxAlt10); /* bit clock */
    PORT_SetPinMux(PORT3, 17U, kPORT_MuxAlt10); /* word select: left/right */
    PORT_SetPinMux(PORT2, 8U, kPORT_MuxAlt10);  /* data */

    /* Audio clock: PLL1 makes 24.576 MHz from the board's 24 MHz crystal
     * (24 / 25 x 512 / 20). 24.576 MHz / 32 kHz / 32 bits per frame = 24, a whole number.
     * The chip's own oscillator ran 0.3 % fast: every note 6 cents sharp (LEARNING #46). */
    CLOCK_SetupExtClocking(BOARD_XTAL0_CLK_HZ);
    const pll_setup_t pll1 = {
        .pllctrl = SCG_SPLLCTRL_SOURCE(0U) | SCG_SPLLCTRL_SELI(15U) | SCG_SPLLCTRL_SELP(31U),
        .pllndiv = SCG_SPLLNDIV_NDIV(25U),
        .pllpdiv = SCG_SPLLPDIV_PDIV(10U),
        .pllmdiv = SCG_SPLLMDIV_MDIV(512U),
        .pllRate = 24576000U,
    };
    CLOCK_EnableClock(kCLOCK_Scg);
    CLOCK_SetPLL1Freq(&pll1);
    CLOCK_SetClkDiv(kCLOCK_DivPLL1Clk0, 1U);
    CLOCK_SetClkDiv(kCLOCK_DivSai1Clk, 1U);
    CLOCK_AttachClk(kPLL1_CLK0_to_SAI1);

    /* SAI1 as I2S master: standard I2S framing, 16-bit words, left + right. */
    SAI_Init(SAI1);
    SAI_GetClassicI2SConfig(&cfg, kSAI_WordWidth16bits, kSAI_Stereo, 1U << 0);
    cfg.masterSlave = kSAI_Master;
    SAI_TxSetConfig(SAI1, &cfg);
    SAI_TxSetBitClockRate(SAI1, CLOCK_GetSaiClkFreq(1U), AUDIO_RATE, kSAI_WordWidth16bits, 2U);

    sai_master_clock_t mclk = {.mclkOutputEnable = true, .mclkHz = 24576000U, .mclkSourceClkHz = 24576000U};
    SAI_SetMasterClockConfig(SAI1, &mclk); /* internal master clock; the DAC doesn't need the pin */

    /* Interrupt whenever the 8-word output FIFO drops to half full. */
    EnableIRQ(SAI1_IRQn);
    SAI_TxEnableInterrupts(SAI1, kSAI_FIFORequestInterruptEnable | kSAI_FIFOErrorInterruptEnable);
    SAI_TxEnable(SAI1, true);
}

void audio_play(int note, float hz)
{
    if (note != voice[current].note) /* a new note, or the stylus lifted */
    {
        voice[current].note = 0; /* let it fade */
        if (note)
        {
            current ^= 1; /* the other voice: rises from wherever its own tail has got to */
            voice[current].note = note;
        }
    }
    if (note)
    {
        voice[current].step = (uint32_t)(hz / AUDIO_RATE * 4294967296.0f); /* bends follow */
    }
}

static float backing_level;

void audio_backing_level(int percent)
{
    backing_level = percent / 100.0f;
}

void audio_backing(int i, float hz, float loud)
{
    if (hz > 0.0f)
    {
        voice[MELODY + i].step  = (uint32_t)(hz / AUDIO_RATE * 4294967296.0f);
        voice[MELODY + i].share = loud * backing_level;
    }
    voice[MELODY + i].note = hz > 0.0f;
}

/* Squared: ears judge loudness by ratios, so a straight line crams the audible range into
 * the bottom of the turn (LEARNING #28). */
void audio_volume(float knob)
{
    volume = (int32_t)(LEVEL_MAX * knob * knob);
}

void audio_wave(int w)
{
    wave = w;
}

/* D6: low-pass filter. Above the cutoff, harmonics are turned down: knob down = dark and
 * muffled, up = bright. The knob is exponential (60 Hz … 15 kHz) because pitch is: each
 * equal turn moves the cutoff by the same musical interval (LEARNING #37). */
void audio_cutoff(float knob)
{
    float g  = tanf(3.14159265f * 60.0f * powf(250.0f, knob) / AUDIO_RATE);
    float a1 = 1.0f / (1.0f + g * (g + damping));
    fa1      = a1;
    fa2      = g * a1;
    fa3      = g * g * a1;
}

/* Half a semitone is a pitch ratio of 2^(1/24) = 1.029. The bottom 2 % is off: a knob at its
 * end still reads a few counts. */
void audio_vibrato(float knob)
{
    vibrato = 0.029f * MAX(knob - 0.02f, 0.0f);
}

void audio_resonance(int percent)
{
    damping = 1.41421356f - 0.0121f * percent;
    drive   = 1.0f / (1.0f + 0.015f * percent);
}

void audio_sub(int percent)
{
    sub = percent / 100.0f;
}

/* Never quite instant: a level that jumps is a click. */
void audio_attack(int ms)
{
    attack = FRACTION(MAX(ms, 2));
}

void audio_release(int ms)
{
    release = FRACTION(MAX(ms, 5));
}

void audio_echo(int percent)
{
    echo_mix = percent / 100.0f;
}

void audio_echo_time(int ms)
{
    echo_delay = ms * (AUDIO_RATE / 1000.0f);
}

void audio_vibrato_speed(int hz)
{
    vibrato_step = (uint32_t)(hz / (float)AUDIO_RATE * 4294967296.0f);
}

/* PolyBLEP: a square or saw jumps from top to bottom in no time, and that sharp edge holds
 * tones far above half the sample rate (16 kHz). Those fold back down as false, out-of-tune
 * tones. Rounding the jump off over the sample on each side removes most of them
 * (LEARNING #34). t = position in the cycle 0..1, dt = cycle fraction per sample. */
static float blep(float t, float dt)
{
    if (t < dt) /* just after the jump */
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) /* just before it */
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

/* One cycle of the chosen wave, -1..1. Square and saw are scaled down to sound about as
 * loud as the sine: their extra harmonics add loudness. */
static float osc(uint32_t phase, uint32_t inc)
{
    float t = phase / 4294967296.0f, dt = inc / 4294967296.0f;

    switch (wave)
    {
    case WAVE_SQUARE:
        return 0.5f * ((t < 0.5f ? 1.0f : -1.0f) + blep(t, dt) - blep(fmodf(t + 0.5f, 1.0f), dt));
    case WAVE_SAW:
        return 0.6f * (2.0f * t - 1.0f - blep(t, dt));
    case WAVE_TRIANGLE: /* no jumps, harmonics fade fast: needs no rounding */
        return 4.0f * fabsf(t - 0.5f) - 1.0f;
    default: /* sine: blend the two table entries around the phase (LEARNING #31) */
    {
        uint32_t i = phase >> 24;
        float a = sine[i], b = sine[(i + 1) & 255];
        return (a + (b - a) * ((phase & 0xFFFFFF) / 16777216.0f)) / 32768.0f;
    }
    }
}

/* One sample: both voices, each its wave times its envelope level, then the filter. */
static int16_t next_sample(void)
{
    static float ic1, ic2; /* the filter's memory: like the charge on its two capacitors */
    static uint32_t lfo;   /* where the vibrato's sine is, in 2^32ths of a cycle */
    float s = 0.0f, bend = 1.0f + vibrato * sine[(lfo += vibrato_step) >> 24] / 32768.0f;

    for (int i = 0; i < VOICES; i++)
    {
        bool melody  = i < MELODY; /* the backing keeps its own short envelope: no vibrato, no sub */
        float target = voice[i].note ? volume * voice[i].share : 0.0f;
        if (target == 0.0f && voice[i].level < 0.01f)
        {
            continue; /* a silent voice costs no time */
        }
        float rate = target > voice[i].level ? (melody ? attack : FRACTION(3)) : (melody ? release : FRACTION(40));
        voice[i].level += (target - voice[i].level) * rate;
        uint32_t step = melody ? (uint32_t)(voice[i].step * bend) : voice[i].step;
        voice[i].phase += step;
        float w = osc(voice[i].phase, step);
        if (melody && sub > 0.0f)
        {
            voice[i].sub_phase += step / 2U; /* half the speed = an octave down */
            w = (w + sub * osc(voice[i].sub_phase, step / 2U)) / (1.0f + sub);
        }
        s += w * voice[i].level * drive;
    }
    s += samples_mix(bend, volume, release) * drive;

    /* State-variable filter, solved so it stays stable at any cutoff (A. Simper's
     * "trapezoidal" form). v2 is the low-pass output. */
    float v3 = s - ic2, v1 = fa1 * ic1 + fa2 * v3, v2 = ic2 + fa2 * ic1 + fa3 * v3;
    ic1 = 2.0f * v1 - ic1;
    ic2 = 2.0f * v2 - ic2;
    s   = v2;

    /* Play what was heard `delay` samples ago, and record this sample with a fainter copy of
     * that on top: the copy comes round again, fainter each time (LEARNING #40). The delay
     * glides to a new time instead of jumping, which would click; like a tape speeding up. */
    static int at;
    static float delay;
    delay += (echo_delay - delay) * 0.0003f;
    float back = at - delay + (at < delay ? ECHO_LEN : 0);
    int i      = (int)back % ECHO_LEN;
    float tail = (echo[i] + (echo[(i + 1) % ECHO_LEN] - echo[i]) * (back - (int)back)) / 8.0f;
    echo[at]   = (int16_t)MAX(MIN((s + ECHO_REPEAT * tail) * 8.0f, 32767.0f), -32768.0f);
    at         = (at + 1) % ECHO_LEN;
    s += echo_mix * tail;
    s += samples_track_mix(volume * backing_level); /* past the filter and echo: those are for the melody */
    s = MAX(MIN(s, LEVEL_MAX), -LEVEL_MAX); /* two overlapping notes stay under the cap */
    s += usb_sound(s / LEVEL_MAX) * volume;  /* the computer's sound joins; ours goes to it at full scale */
    return (int16_t)MAX(MIN(s, 2 * LEVEL_MAX), -2 * LEVEL_MAX); /* ~0.4 W of the speaker's 1 W */
}

static int16_t recent[AUDIO_RECENT];
static volatile uint32_t played;

void audio_recent(int16_t sound[AUDIO_RECENT])
{
    uint32_t from = played / 2U;
    for (uint32_t i = 0; i < AUDIO_RECENT; i++)
    {
        sound[i] = recent[(from + i) % AUDIO_RECENT];
    }
}

/* Runs 16,000 times a second: refill 2 frames (left + right words) into the FIFO. */
void SAI1_IRQHandler(void)
{
    if (SAI_TxGetStatusFlag(SAI1) & kSAI_FIFOErrorFlag) /* we were too late once */
    {
        SAI_TxClearStatusFlags(SAI1, kSAI_FIFOErrorFlag);
    }
    for (int frame = 0; frame < 2; frame++)
    {
        uint16_t s = (uint16_t)next_sample();
        recent[played++ / 2U % AUDIO_RECENT] = (int16_t)s;
        SAI_WriteData(SAI1, 0U, s); /* left */
        SAI_WriteData(SAI1, 0U, s); /* right */
    }
    SDK_ISR_EXIT_BARRIER;
}
