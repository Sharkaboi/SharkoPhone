#pragma once

/* What the five touch pads play while held: a chord each (C, Dm, F, G, Am) in a chosen
 * style, or five fixed loops in C (D10). Or a track each from the SD card: tap = start, tap
 * again = stop; without tracks on the card they play the chords. */
enum { PADS_DRONE, PADS_BASS, PADS_ARP, PADS_STABS, PADS_LOOPS, PADS_TRACKS, PADS_MODES };

void backing_mode(int mode);
void backing_tempo(int bpm);

/* Call every pass with the pads held right now (bit 0 = first pad). */
void backing_update(unsigned held);
