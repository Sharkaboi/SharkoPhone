#pragma once
/* What usb.c needs from each of the two devices: a description for the computer, and the
 * functions the SDK's USB library calls. */
#include "usb_device_config.h"
#include "usb.h"
#include "usb_device.h"
#include "usb_device_class.h"

#define HIGH_SPEED_1_MS 4U /* endpoint interval: 2^(4-1) steps of 1/8 ms */
#define U16(x)          (uint8_t)(x), (uint8_t)((x) >> 8)

extern uint8_t drive_descriptor[], sound_descriptor[];
extern usb_device_class_config_struct_t drive_class[1], sound_class[2];

void drive_open(void);                        /* wake the card */
void sound_stream(int interface, bool start); /* the computer starts or stops listening (2) or playing (1) */
