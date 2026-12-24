#pragma GCC optimize("O2") /* like audio.c: samples_mix() runs in the audio interrupt */
#include "samples.h"
#include "audio/audio.h"
#include "sd/sd.h"
#include "touch/touch.h"
#include "ff.h"
#include "fsl_common.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define ROOT "/STYLO/SAMPLES"
#define KEYS 13
#define VOICES 3
#define TRACK 2 /* the voice that loops a backing track; 0 and 1 play the keys */
#define RING 8192U /* samples waiting per voice: 0.19 s at 44.1 kHz, longer than any card pause */

typedef struct
{
    FIL file; /* opened once per bank, so a key press starts in a few ms */
    uint32_t start, bytes, rate;
    unsigned channels, width; /* width = bytes per number: 1 (8-bit), 2, 3... */
} clip_t;

static clip_t clip[KEYS], track[PADS];
static bool pitched; /* one clip for all keys */
static bool ready;
static int bank, banks;
static char name[17];

/* The main loop writes a clip into the ring, the audio interrupt reads it out at the key's
 * speed. Two voices for the keys, so the last clip can fade under the new one. */
static struct
{
    clip_t clip;
    uint32_t left; /* bytes still on the card */
    int16_t ring[RING];
    volatile uint32_t wrote, read; /* counts since the start; place in the ring = count % RING */
    volatile bool playing, held;
    volatile float step; /* ring samples per output sample */
    float between, level;
} voice[VOICES];
static int current;

/* A WAV file is a list of labelled chunks: "fmt " describes the numbers, "data" holds them. */
static bool open_wav(clip_t *c, const char *path)
{
    struct { char id[4]; uint32_t size; } chunk;
    struct { uint16_t format, channels; uint32_t rate, bytes_per_s; uint16_t frame, bits; } fmt = {0};
    UINT n;

    c->bytes = 0U;
    if (f_open(&c->file, path, FA_READ) != FR_OK || f_lseek(&c->file, 12U) != FR_OK) /* skip "RIFF....WAVE" */
    {
        return false;
    }
    while (f_read(&c->file, &chunk, sizeof chunk, &n) == FR_OK && n == sizeof chunk)
    {
        uint32_t next = f_tell(&c->file) + chunk.size + (chunk.size & 1U);
        if (memcmp(chunk.id, "fmt ", 4) == 0)
        {
            f_read(&c->file, &fmt, sizeof fmt, &n);
        }
        if (memcmp(chunk.id, "data", 4) == 0 && fmt.channels && fmt.bits >= 8U && fmt.format != 3U) /* 3 = float */
        {
            c->start    = f_tell(&c->file);
            c->bytes    = chunk.size;
            c->rate     = fmt.rate;
            c->channels = fmt.channels;
            c->width    = fmt.bits / 8U;
            return true;
        }
        f_lseek(&c->file, next);
    }
    return false;
}

/* The nth entry of a kind in a folder. */
static bool entry(const char *folder, bool want_folder, int n, FILINFO *info)
{
    static DIR dir;
    bool found = false;
    if (f_opendir(&dir, folder) != FR_OK)
    {
        return false;
    }
    while (!found && f_readdir(&dir, info) == FR_OK && info->fname[0])
    {
        const char *end = strrchr(info->fname, '.');
        bool fits       = info->fattrib & AM_DIR ? want_folder : !want_folder && end && strcasecmp(end, ".wav") == 0;
        found           = fits && n-- == 0;
    }
    f_closedir(&dir);
    return found;
}

static bool open_bank(void)
{
    static FILINFO info; /* static: the stack is only 2 KB */
    static char folder[280], path[560];
    int found = 0;

    if (!entry(ROOT, true, bank, &info))
    {
        return false;
    }
    snprintf(name, sizeof name, "%.16s", info.fname);
    snprintf(folder, sizeof folder, ROOT "/%s", info.fname);
    voice[0].playing = voice[1].playing = false;
    for (int i = 0; i < KEYS; i++)
    {
        snprintf(path, sizeof path, "%s/%02d.WAV", folder, i + 1);
        found += open_wav(&clip[i], path);
    }
    pitched = found == 0;
    if (pitched && entry(folder, false, 0, &info))
    {
        snprintf(path, sizeof path, "%s/%s", folder, info.fname);
        found = open_wav(&clip[0], path);
    }
    return true;
}

void samples_next_bank(void)
{
    bank  = (bank + 1) % MAX(banks, 1);
    ready = ready && open_bank();
}

const char *samples_bank(void)
{
    return name;
}

/* Move up to 2 KB (~2 ms) of a clip from the card into its ring, mixed to mono. False = card gone. */
static bool feed(int i)
{
    static uint8_t raw[2048];
    clip_t *c      = &voice[i].clip;
    uint32_t frame = c->channels * c->width;
    UINT n         = MIN(voice[i].left, sizeof raw - f_tell(&c->file) % 512U); /* whole blocks are fastest */

    n -= n % frame;
    if (n / frame > RING - (voice[i].wrote - voice[i].read))
    {
        return true; /* no room yet */
    }
    if (n && f_read(&c->file, raw, n, &n) != FR_OK)
    {
        return false;
    }
    voice[i].left = n < frame ? 0U : voice[i].left - n;
    for (const uint8_t *p = raw; p + frame <= raw + n; voice[i].wrote++)
    {
        int32_t sum = 0;
        for (unsigned ch = 0; ch < c->channels; ch++, p += c->width) /* the top 16 bits of each number */
        {
            sum += c->width == 1U ? (p[0] - 128) * 256 : (int16_t)(p[c->width - 2U] | p[c->width - 1U] << 8);
        }
        voice[i].ring[voice[i].wrote % RING] = (int16_t)(sum / (int32_t)c->channels);
    }
    if (i == TRACK && voice[i].left == 0U) /* round again; the ring hides the jump */
    {
        voice[i].left = c->bytes;
        return f_lseek(&c->file, c->start) == FR_OK;
    }
    return true;
}

void samples_stop(void)
{
    ready = voice[0].playing = voice[1].playing = voice[TRACK].playing = false;
}

bool samples_poll(void)
{
    static int wait;
    if (!ready && ++wait % 1000 == 0 && sd_mount())
    {
        static FILINFO info;
        for (banks = 0; entry(ROOT, true, banks, &info); banks++)
        {
        }
        bank  = 0;
        ready = open_bank();
        for (int i = 0; i < PADS; i++)
        {
            char path[] = "/STYLO/TRACKS/01.WAV";
            path[15] += i;
            open_wav(&track[i], path);
        }
    }
    for (int n = 0; n < 2 * VOICES && ready; n++) /* each voice twice: high notes eat the clip fast */
    {
        int i = n % VOICES;
        if (voice[i].playing && voice[i].left && !feed(i))
        {
            samples_stop();
        }
    }
    return ready;
}

/* Play a clip from its beginning. */
static void start(int i, const clip_t *c, float step)
{
    voice[i].playing = false; /* hands off, interrupt */
    voice[i].clip    = *c;
    voice[i].left    = c->bytes;
    voice[i].wrote = voice[i].read = 0U;
    voice[i].step    = step;
    voice[i].between = 0.0f;
    voice[i].level   = -1.0f; /* start at full volume: the clip has its own attack */
    voice[i].held    = true;
    ready            = f_lseek(&voice[i].clip.file, c->start) == FR_OK;
    do
    {
        ready = ready && feed(i);
    } while (ready && voice[i].left && voice[i].wrote < step * 400.0f); /* 12 ms ahead */
    voice[i].playing = ready;
}

void samples_play(int key, float semitones)
{
    static int was;
    clip_t *c  = &clip[pitched ? 0 : MAX(key - 1, 0)];
    float step = c->rate / (float)AUDIO_RATE * powf(2.0f, (semitones + (pitched ? key - 1 : 0)) / 12.0f);

    if (key != was && (key || pitched))
    {
        voice[current].held = false; /* let it fade */
    }
    if (key && key != was && c->bytes && ready)
    {
        current ^= 1;
        start(current, c, step);
    }
    else if (key)
    {
        voice[current].step = step; /* bends follow */
    }
    was = key;
}

bool samples_have_tracks(void)
{
    return ready && track[0].bytes;
}

void samples_track(int pad)
{
    static int was = -1;
    if (!ready)
    {
        was = -1; /* start again when the card is back */
        return;
    }
    if (pad != was)
    {
        voice[TRACK].held = false;
        was               = pad;
        if (pad >= 0 && track[pad].bytes)
        {
            start(TRACK, &track[pad], track[pad].rate / (float)AUDIO_RATE);
        }
    }
}

/* One voice's next sample. Its volume glides to the target at the given rate. */
static float next(int i, float target, float rate, float bend)
{
    uint32_t r = voice[i].read;
    if (!voice[i].playing)
    {
        return 0.0f;
    }
    if ((int32_t)(voice[i].wrote - r) < 2) /* nothing to play: the end, or the card is late */
    {
        voice[i].playing = voice[i].left != 0U;
        return 0.0f;
    }
    target = voice[i].held ? target : 0.0f;
    if (voice[i].level < 0.0f)
    {
        voice[i].level = target;
    }
    voice[i].level += (target - voice[i].level) * rate;
    if (!voice[i].held && voice[i].level < 0.5f)
    {
        voice[i].playing = false;
    }
    /* Another speed than recorded lands between two samples: blend them. */
    float a = voice[i].ring[r % RING], b = voice[i].ring[(r + 1U) % RING];
    float s = (a + (b - a) * voice[i].between) * voice[i].level / 32768.0f;
    voice[i].between += voice[i].step * bend;
    uint32_t whole = (uint32_t)voice[i].between;
    voice[i].between -= whole;
    voice[i].read = r + whole;
    return s;
}

float samples_mix(float bend, float volume, float release)
{
    float s = 0.0f;
    for (int i = 0; i < TRACK; i++)
    {
        s += next(i, volume, voice[i].held || !pitched ? 0.005f : release, bend);
    }
    return s;
}

float samples_track_mix(float volume)
{
    return next(TRACK, volume, 0.005f, 1.0f);
}
