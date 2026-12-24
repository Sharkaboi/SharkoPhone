#pragma once
#include <stdbool.h>

/* The board's own USB-C socket, J11 (D24). It is one device at a time:
 *   USB_SYNTH = a sound card: the computer records what we play, and plays through our speaker
 *   USB_COPY  = the SD card as a drive: the computer has the card, we leave it alone */
enum { USB_SYNTH, USB_COPY };
void usb_mode(int mode); /* unplugs, then plugs in again as the other device */
bool usb_copying(void);

/* The audio interrupt's side: hand over one of our samples, get one of the computer's. -1..1. */
float usb_sound(float ours);
