#pragma GCC optimize("O2") /* redrawn 20 times a second while playing */
#include "oled.h"
#include "fonts.h"
#include "i2c/i2c.h"
#include "fsl_debug_console.h"
#include <string.h>

#define ADDR 0x3CU
#define CMD  0x00U /* first byte of a write: "what follows are commands" */
#define DATA 0x40U /* first byte of a write: "what follows are pixels" */

#define IN_CASE 0 /* 1 = turn the picture 180 degrees: in the case the pins face the player (D25) */

/* The SSD1306's own memory layout: 8 horizontal bands ("pages") of 128 bytes.
 * Each byte is a vertical strip of 8 pixels, bit 0 at the top. 1 bit per pixel = 1 KB. */
static uint8_t frame[OLED_H / 8][OLED_W];
static bool ready; /* panel set up since the last failed write */

bool oled_init(void)
{
    static const uint8_t init[] = {
        0xAE,       /* display off while configuring */
        0xD5, 0x80, /* internal clock: default */
        0xA8, 0x3F, /* 64 rows */
        0xD3, 0x00, /* no vertical offset */
        0x40,       /* start at memory row 0 */
        0x8D, 0x14, /* charge pump on: makes the ~7 V the OLED needs from 3.3 V */
        0x20, 0x00, /* bytes fill left to right, then wrap to the next page */
        IN_CASE ? 0xA0 : 0xA1, /* first column left or right */
        IN_CASE ? 0xC0 : 0xC8, /* first row at the top or bottom */
        0xDA, 0x12, /* row wiring used by 128x64 panels */
        0x81, 0xCF, /* contrast */
        0xD9, 0xF1, /* pre-charge time */
        0xDB, 0x40, /* "off" pixel voltage level */
        0xA4, 0xA6, /* show memory, not inverted */
        0xAF,       /* display on */
    };
    ready = i2c_write(ADDR, CMD, init, sizeof init);
    return ready;
}

void oled_clear(void)
{
    memset(frame, 0, sizeof frame);
}

void oled_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H)
    {
        return;
    }
    uint8_t bit = 1U << (y % 8);
    if (on)
    {
        frame[y / 8][x] |= bit;
    }
    else
    {
        frame[y / 8][x] &= ~bit;
    }
}

void oled_flip(int x, int y, int w, int h)
{
    for (int dx = 0; dx < w; dx++)
    {
        for (int dy = 0; dy < h; dy++)
        {
            bool corner = h > 4 && (dx == 0 || dx == w - 1) && (dy == 0 || dy == h - 1);
            int px = x + dx, py = y + dy;
            if (!corner && px >= 0 && px < OLED_W && py >= 0 && py < OLED_H)
            {
                frame[py / 8][px] ^= 1U << (py % 8);
            }
        }
    }
}

int oled_text(int size, int x, int y, const char *s)
{
    const uint32_t *column = size == BIG ? BIG_COLUMN : SMALL_COLUMN;
    const uint16_t *at     = size == BIG ? BIG_AT : SMALL_AT;
    for (; *s; s++)
    {
        int c = *s < 32 || *s > 126 ? 0 : *s - 32;
        for (int i = at[c]; i < at[c + 1]; i++, x++)
        {
            for (uint32_t dots = column[i], row = 0; dots; dots >>= 1, row++)
            {
                if (dots & 1U)
                {
                    oled_pixel(x, y + (int)row, true);
                }
            }
        }
    }
    return x;
}

static int piece = -1; /* next one to send: 0 = "a whole screen follows", 1..8 = a band each; -1 = nothing queued */

void oled_show(void)
{
    static uint8_t shown[sizeof frame];
    if (memcmp(shown, frame, sizeof frame) != 0) /* nothing new: keep the bus quiet */
    {
        memcpy(shown, frame, sizeof frame);
        piece = 0;
    }
}

bool oled_busy(void)
{
    return piece >= 0;
}

uint8_t *oled_frame(void)
{
    return frame[0];
}

/* The whole frame takes ~25 ms, a band 3 ms, in the background: here we only start the next one.
 * A failed write means the bus or the panel got upset: free the bus, then keep setting
 * the panel up until it answers, and resend the frame. Without the setup, data still
 * lands but the panel can stay dark. */
void oled_poll(void)
{
    static const uint8_t whole_screen[] = {0x21, 0, OLED_W - 1, 0x22, 0, OLED_H / 8 - 1};

    if (piece < 0 || i2c_busy())
    {
        return;
    }
    if (i2c_failed())
    {
        PRINTF("I2C write failed: recovering\r\n");
        i2c_recover();
        ready = false;
    }
    if (!ready)
    {
        piece = 0;
        if (!oled_init())
        {
            i2c_recover();
            return;
        }
    }
    if (piece > OLED_H / 8) /* the last band has arrived */
    {
        piece = -1;
    }
    else if (piece++ == 0)
    {
        i2c_send(ADDR, CMD, whole_screen, sizeof whole_screen);
    }
    else
    {
        i2c_send(ADDR, DATA, frame[piece - 2], OLED_W);
    }
}
