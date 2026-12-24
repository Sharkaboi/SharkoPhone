#pragma once

/* Sound out to the UDA1334A DAC over I2S: 32 kHz, 16-bit, stereo.
 * BCLK = P3_16, WSEL = P3_17, DIN = P2_8. */
#define AUDIO_RATE 32000
#include <stdint.h>

void audio_init(void);

#define AUDIO_RECENT 256
void audio_recent(int16_t sound[AUDIO_RECENT]); /* the last 16 ms played, every second sample */

/* Call every pass. note identifies the key (0 = none): a new note swells in on a fresh
 * voice while the last one fades out. hz may change during a note (tune knob). */
void audio_play(int note, float hz);

/* Voice 0..2 under the melody: hz = 0 lets it fade; loud = its share, 0..1. */
void audio_backing(int i, float hz, float loud);
void audio_backing_level(int percent);

/* Loudness from the volume knob's position: 0 = silent ... 1 = the capped maximum. */
void audio_volume(float knob);

enum { WAVE_SQUARE, WAVE_SAW, WAVE_TRIANGLE, WAVE_SINE, WAVES };
void audio_wave(int w);

/* Low-pass cutoff from the knob's position: 0 = dark (60 Hz) ... 1 = open (15 kHz). */
void audio_cutoff(float knob);

/* Vibrato depth: 0 = off ... 1 = half a semitone up and down. */
void audio_vibrato(float knob);

/* Menu settings. */
void audio_resonance(int percent);  /* emphasis at the cutoff: 0 = none ... 100 = whistling */
void audio_sub(int percent);        /* the same wave an octave below, mixed in */
void audio_attack(int ms);          /* fade-in and ring-out: time constants */
void audio_release(int ms);
void audio_vibrato_speed(int hz);
void audio_echo(int percent);       /* loudness of the repeats: 0 = off */
void audio_echo_time(int ms);       /* gap between repeats, up to ECHO_MAX_MS */
#define ECHO_MAX_MS 600
