#include "touch.h"
#include "i2c/i2c.h"
#include "fsl_common.h"

#define ADDR 0x5AU

static bool set(uint8_t reg, uint8_t value)
{
    return i2c_write(ADDR, reg, &value, 1U);
}

/* The chip charges each pad a thousand times a second and measures the voltage it reaches: a
 * finger adds capacitance, so the same charge reaches less (LEARNING #16). It follows slow
 * drift (damp, warmth) by itself and compares against that baseline. */
bool touch_init(void)
{
    /* NXP's quick-start values (AN3944), except 0x32: at their 2 the baseline looks every few
     * ms and swallows a finger that approaches slowly (small steps count as drift, AN3891).
     * At 255 it looks about once a second, and a finger is then always a big step. */
    static const uint8_t SETUP[][2] = {
        {0x2B, 0x01}, {0x2C, 0x01}, {0x2D, 0x00}, {0x2E, 0x00}, /* baseline goes up at once: a finger lifted */
        {0x2F, 0x01}, {0x30, 0x01}, {0x31, 0xFF}, {0x32, 0xFF}, /* ... and down very slowly */
        {0x33, 0x00}, {0x34, 0x00}, {0x35, 0x00},               /* frozen while touched, so a long hold stays held */
        {0x5C, 0x10}, {0x5D, 0x20},                             /* 16 uA, 0.5 us, a reading every 1 ms */
        {0x7D, 200}, {0x7E, 130}, {0x7F, 180}, {0x7B, 0x0B},    /* tune each pad's charge at start-up, for 3.3 V */
    };
    uint8_t check;
    bool ok = set(0x80, 0x63); /* reset */

    SDK_DelayAtLeastUs(1000U, SystemCoreClock);
    ok = ok && i2c_read(ADDR, 0x5D, &check, 1U) && check == 0x24; /* its value after a reset */
    for (unsigned i = 0; ok && i < ARRAY_SIZE(SETUP); i++)
    {
        ok = set(SETUP[i][0], SETUP[i][1]);
    }
    for (uint8_t pad = 0; ok && pad < PADS; pad++)
    {
        ok = set(0x41 + 2 * pad, TOUCH_ON) && set(0x42 + 2 * pad, TOUCH_OFF);
    }
    return ok && set(0x5E, 0x80 | PADS); /* run, with the first PADS electrodes */
}

unsigned touch_read(void)
{
    static uint8_t held; /* a failed read keeps the last answer, so a glitch can't cut a loop */
    i2c_read(ADDR, 0x00, &held, 1U);
    return held & ((1U << PADS) - 1U);
}

bool touch_strength(int drop[PADS])
{
    uint8_t now[2 * PADS], base[PADS];
    if (!i2c_read(ADDR, 0x04, now, sizeof now) || !i2c_read(ADDR, 0x1E, base, sizeof base))
    {
        return false;
    }
    for (int i = 0; i < PADS; i++)
    {
        drop[i] = base[i] * 4 - (now[2 * i] | now[2 * i + 1] << 8);
    }
    return true;
}
