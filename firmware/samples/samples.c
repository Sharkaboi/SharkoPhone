#pragma GCC optimize("O2") /* like audio.c: samples_mix() runs in the audio interrupt */
#include "samples.h"
#include "audio/audio.h"
#include "sd/sd.h"
#include "fsl_common.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define FOLDER "/STYLO/SAMPLES"
#define KEYS 13
#define VOICES 3
#define TRACK 2 /* the voice that loops a backing track; 0 and 1 play the keys */
#define RING 8U /* card blocks waiting per voice: 0.24 s, longer than any card pause */

/* A card block holds 32 packets of 16 bytes: one byte says how to unpack, 15 hold 30 samples of
 * 4 bits each. All clips are mono, 32 kHz. */
#define BLOCK  512U
#define PACKET 30U
#define IN_BLOCK (BLOCK / 16U * PACKET) /* 960 samples */

/* A .SND file: this list in the first card block, then the clips, each from a new block on. */
typedef struct
{
    FIL file;
    struct
    {
        char magic[4];
        uint32_t clips;
        struct
        {
            uint32_t block, samples; /* where it starts in the file, how long it is */
        } clip[KEYS];
    } list;
} sounds_t;

static sounds_t bank, tracks;
static bool ready;
static int number, banks;
static char name[17];

/* The main loop puts a clip's blocks into the ring, the audio interrupt unpacks them at the
 * key's speed. Two voices for the keys, so the last clip can fade under the new one. */
static struct
{
    FIL file; /* its own copy: two voices read one file at different places */
    uint32_t first, blocks, samples;
    uint8_t ring[RING][BLOCK];
    volatile uint32_t wrote, place; /* blocks put in, samples taken out; both only grow */
    uint32_t end;                   /* the place where the clip is over */
    volatile bool playing, held;
    volatile float step; /* clip samples per output sample */
    float between, level;
    int32_t now, last, from; /* the newest sample, the two before it */
} voice[VOICES];
static int current;

static bool open_sounds(sounds_t *s, const char *path)
{
    UINT n;
    bool found = f_open(&s->file, path, FA_READ) == FR_OK;
    if (!found || f_read(&s->file, &s->list, sizeof s->list, &n) != FR_OK || memcmp(s->list.magic, "SND1", 4) != 0)
    {
        memset(&s->list, 0, sizeof s->list); /* not ours: no clips */
    }
    return found;
}

static bool open_bank(void)
{
    static FILINFO info; /* static: the stack is small */
    static char path[sizeof FOLDER + sizeof info.fname];

    voice[0].playing = voice[1].playing = false;
    if (!sd_entry(FOLDER, ".snd", number, &info))
    {
        return false;
    }
    snprintf(name, sizeof name, "%.*s", (int)MIN(strlen(info.fname) - 4U, 16U), info.fname);
    snprintf(path, sizeof path, FOLDER "/%s", info.fname);
    return open_sounds(&bank, path);
}

void samples_next_bank(void)
{
    number = (number + 1) % MAX(banks, 1);
    ready  = ready && open_bank();
}

const char *samples_bank(void)
{
    return name;
}

/* Is there more of this voice's clip on the card? */
static bool more(int i)
{
    return i == TRACK || voice[i].wrote < voice[i].blocks;
}

/* How long a voice can play on without the card, in output samples. */
static float lasts(int i)
{
    return (voice[i].wrote * IN_BLOCK - voice[i].place) / voice[i].step;
}

/* Up to 2 KB (~1 ms) of a clip from the card straight into its ring. False = card gone. */
static bool feed(int i)
{
    uint32_t at = voice[i].wrote % voice[i].blocks, slot = voice[i].wrote % RING;
    uint32_t room = RING - (voice[i].wrote - voice[i].place / IN_BLOCK);
    uint32_t want = MIN(voice[i].wrote ? RING / 2U : 1U, voice[i].blocks - at); /* a first block at once, then bigger bites */
    UINT n;

    if (room < want)
    {
        return true;
    }
    n = MIN(want, RING - slot) * BLOCK;
    if ((at == 0U && f_lseek(&voice[i].file, voice[i].first * BLOCK) != FR_OK) ||
        f_read(&voice[i].file, voice[i].ring[slot], n, &n) != FR_OK || n == 0U)
    {
        return false;
    }
    voice[i].wrote += n / BLOCK;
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
        for (banks = 0; sd_entry(FOLDER, ".snd", banks, &info); banks++)
        {
        }
        number = 0;
        ready  = open_bank();
        open_sounds(&tracks, "/STYLO/TRACKS.SND");
    }
    int hungry = -1; /* one bite a pass, for the voice that runs dry first */
    for (int i = 0; i < VOICES; i++)
    {
        if (voice[i].playing && more(i) && (hungry < 0 || lasts(i) < lasts(hungry)))
        {
            hungry = i;
        }
    }
    if (ready && hungry >= 0 && !feed(hungry))
    {
        samples_stop();
    }
    return ready;
}

/* Play a clip from its beginning. */
static void start(int i, const sounds_t *s, int clip, float step)
{
    voice[i].playing = false; /* hands off, interrupt */
    voice[i].file    = s->file;
    voice[i].first   = s->list.clip[clip].block;
    voice[i].samples = voice[i].end = s->list.clip[clip].samples;
    voice[i].blocks  = (voice[i].samples + IN_BLOCK - 1U) / IN_BLOCK;
    voice[i].wrote = voice[i].place = 0U;
    voice[i].now = voice[i].last = voice[i].from = 0;
    voice[i].step    = step;
    voice[i].between = 1.0f;
    voice[i].level   = -1.0f; /* start at full volume: the clip has its own attack */
    voice[i].held    = true;
    do
    {
        ready = ready && feed(i);
    } while (ready && more(i) && lasts(i) < 0.012f * AUDIO_RATE);
    voice[i].playing = ready;
}

void samples_play(int key, float semitones)
{
    static int was;
    bool pitched = bank.list.clips == 1U;
    int clip     = pitched ? 0 : MAX(key - 1, 0);
    float step   = powf(2.0f, (semitones + (pitched ? key - 1 : 0)) / 12.0f);

    if (key != was && (key || pitched))
    {
        voice[current].held = false; /* let it fade */
    }
    if (key && key != was && bank.list.clip[clip].samples && ready)
    {
        current ^= 1;
        start(current, &bank, clip, step);
    }
    else if (key)
    {
        voice[current].step = step; /* bends follow */
    }
    was = key;
}

bool samples_have_tracks(void)
{
    return ready && tracks.list.clips;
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
        if (pad >= 0 && tracks.list.clip[pad].samples)
        {
            start(TRACK, &tracks, pad, 1.0f);
        }
    }
}

/* Unpack the next sample: a guess from the two before it, plus a stored 4-bit correction,
 * scaled to how wrong the guesses are in this packet (LEARNING #50). False = nothing left. */
static bool unpack(int i)
{
    static const int8_t GUESS[16][2] = {{0, 0},     {32, 0},    {48, 0},    {60, 0},     {63, 0},     {80, -24},
                                        {96, -40},  {104, -44}, {115, -52}, {98, -55},   {112, -56},  {118, -58},
                                        {122, -60}, {124, -61}, {126, -62}, {72, -40}}; /* 64ths of each */
    if (voice[i].place == voice[i].end)
    {
        if (i != TRACK)
        {
            return false;
        }
        voice[i].place += (IN_BLOCK - voice[i].end % IN_BLOCK) % IN_BLOCK; /* round again, from its first block */
        voice[i].end = voice[i].place + voice[i].samples;
        voice[i].now = voice[i].last = 0;
    }
    uint32_t place = voice[i].place;
    if (place / IN_BLOCK == voice[i].wrote)
    {
        return false; /* the card is late */
    }
    const uint8_t *packet = voice[i].ring[place / IN_BLOCK % RING] + place % IN_BLOCK / PACKET * 16U;
    const int8_t *guess   = GUESS[packet[0] >> 4];
    uint32_t n            = place % PACKET;
    int32_t fix           = (int8_t)(packet[1U + n / 2U] << (n % 2U ? 0 : 4)) >> 4; /* two to a byte, low half first */
    int32_t s             = ((guess[0] * voice[i].now + guess[1] * voice[i].last) >> 6) + fix * (1 << (packet[0] & 15U));

    voice[i].last  = voice[i].now;
    voice[i].now   = __SSAT(s, 16);
    voice[i].place = place + 1U;
    return true;
}

/* One voice's next sample. Its volume glides to the target at the given rate. */
static float next(int i, float target, float rate, float bend)
{
    if (!voice[i].playing)
    {
        return 0.0f;
    }
    for (; voice[i].between >= 1.0f; voice[i].between -= 1.0f)
    {
        voice[i].from = voice[i].now;
        if (!unpack(i))
        {
            voice[i].playing = more(i);
            return 0.0f;
        }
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
    float s = (voice[i].from + (voice[i].now - voice[i].from) * voice[i].between) * voice[i].level / 32768.0f;
    voice[i].between += voice[i].step * bend;
    return s;
}

float samples_mix(float bend, float volume, float release)
{
    bool pitched = bank.list.clips == 1U;
    float s      = 0.0f;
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
