#pragma once

/* Sound out to the UDA1334A DAC over I2S: 32 kHz, 16-bit, stereo.
 * BCLK = P3_16, WSEL = P3_17, DIN = P2_8. */
#define AUDIO_RATE 32000

void audio_init(void);

/* Call every pass. note identifies the key (0 = none): a new note swells in on a fresh
 * voice while the last one fades out. hz may change during a note (tune knob). */
void audio_play(int note, float hz);

/* Loudness from the volume knob's position: 0 = silent ... 1 = the capped maximum. */
void audio_volume(float knob);

enum { WAVE_SQUARE, WAVE_SAW, WAVE_TRIANGLE, WAVE_SINE, WAVES };
void audio_wave(int w);

/* Low-pass cutoff from the knob's position: 0 = dark (60 Hz) ... 1 = open (15 kHz). */
void audio_cutoff(float knob);

/* Vibrato depth: 0 = off ... 1 = half a semitone up and down. */
void audio_vibrato(float knob);
