#pragma once
#include <stdbool.h>
#include <stdint.h>

/* microSD card on SPI: CS = P1_3, MOSI = P1_0, MISO = P1_2, SCK = P1_1. FAT32. We only read;
 * the computer writes, when the card is a USB drive (usb/drive.c).
 * Once mounted, its files are read with FatFs (ff.h): f_open, f_read, f_opendir... */
bool sd_mount(void); /* look for a card; true when its files can be read */
uint32_t sd_blocks(void); /* wake the card; its size in 512-byte blocks, 0 = no card (or one below 4 GB) */
