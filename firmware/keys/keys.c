#include "keys.h"
#include "fsl_common.h"
#include <stdlib.h>

/* 13 x 1 kOhm ladder + 220 Ohm to 3.3 V (limits a top-key short to 15 mA): key k sits at
 * k x 1000 / 13220 of full scale, so the steps are 310 counts apart. The 100 kOhm pull-down
 * makes "no key" read ~0. */
#define STEP         310
#define IDLE_MAX     260 /* below = no key: idle reads up to ~212 at full volume, C4 >= 320 */
/* A key counts after 3 ms of the same reading (filters the scrape between
 * keys); a lift only after 30 ms of no key, so the stylus bouncing while it rubs a key
 * doesn't cut the note. */
#define STABLE_READS  3
#define RELEASE_READS 30
#define STILL         50 /* counts it may wander meanwhile */

static volatile int shown;

void keys_tick(uint16_t adc)
{
    static int last, same, first;
    int now = adc < IDLE_MAX ? KEY_NONE : (adc + STEP / 2) / STEP; /* nearest step: 1..13 */

    /* After a lift the input capacitor drains in ~10 ms and slides past every lower key. A key only
     * counts if the voltage stands still. */
    bool steady = now == last && (now == KEY_NONE || abs(adc - first) < STILL);
    same  = steady ? MIN(same + 1, RELEASE_READS) : 0;
    first = steady ? first : adc;
    last  = now;
    if (same >= (now == KEY_NONE ? RELEASE_READS : STABLE_READS))
    {
        shown = now;
    }
}

int keys_read(void)
{
    return shown;
}
