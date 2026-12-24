#include "keys.h"
#include "adc/adc.h"
#include "fsl_common.h"

/* 13 x 1 kOhm ladder + 220 Ohm to 3.3 V (limits a top-key short to 15 mA): key k sits at
 * k x 1000 / 13220 of full scale, so the steps are 310 counts apart. The 100 kOhm pull-down
 * makes "no key" read ~0. */
#define STEP         310
#define IDLE_MAX     260 /* below = no key: idle reads up to ~212 at full volume, C4 >= 320 */
/* Read every 1 ms. A key counts after 3 ms of the same reading (filters the scrape between
 * keys); a lift only after 30 ms of no key, so the stylus bouncing while it rubs a key
 * doesn't cut the note. */
#define STABLE_READS  3
#define RELEASE_READS 30

int keys_read(uint16_t *adc)
{
    static int last, same, shown;

    /* Throwaway read first: the ADC's sampling capacitor still holds the last channel's
     * voltage (a knob, up to 3.3 V) and dumps it onto the 100 kOhm stylus node.
     * Wait for the pull-down to drain that, then read for real (LEARNING #30). */
    adc_read(ADC_STYLUS);
    SDK_DelayAtLeastUs(50U, SystemCoreClock);
    *adc    = adc_read(ADC_STYLUS);
    int now = *adc < IDLE_MAX ? KEY_NONE : (*adc + STEP / 2) / STEP; /* nearest step: 1..13 */

    same = (now == last) ? MIN(same + 1, RELEASE_READS) : 0;
    last = now;
    if (same >= (now == KEY_NONE ? RELEASE_READS : STABLE_READS))
    {
        shown = now;
    }
    return shown;
}
