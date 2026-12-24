#pragma once
#include <stdbool.h>

/* Clips from the SD card (D2), in .SND files made from any sounds by tools/card.py or the web
 * page. Each file in /STYLO/SAMPLES is a bank: 13 clips, one per key, or a single one, pitched
 * across the keys. */

/* Call every pass: looks for a card until one has sounds, then keeps the playing clips fed
 * from it. False = nothing to play (no card, or it was pulled out). */
bool samples_poll(void);

void samples_stop(void); /* silent, and hands off the card until samples_poll() finds it again */

const char *samples_bank(void); /* the bank's name */
void samples_next_bank(void);

/* Call every pass. A new key starts its clip. Lifting lets a one-per-key clip play out, but
 * fades a pitched one. semitones = tune knob + octave buttons. */
void samples_play(int key, float semitones);

/* Backing tracks: the clips in /STYLO/TRACKS.SND, one per touch pad, looping. Call
 * samples_track() every pass with the one to play, -1 = none. */
bool samples_have_tracks(void);
void samples_track(int pad);

/* The audio interrupt's side: one sample of what is playing. */
float samples_mix(float bend, float volume, float release);
float samples_track_mix(float volume);
