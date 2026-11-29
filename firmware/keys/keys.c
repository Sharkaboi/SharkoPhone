#include "keys.h"
#include "adc/adc.h"
#include "fsl_common.h"

/* 13 x 1 kOhm ladder across 3.3 V: key k sits at k/13 of full scale,
 * so the steps are 4095 / 13 = 315 counts apart. The 100 kOhm pull-down makes
 * "no key" read ~0. */
#define STEP         315
#define IDLE_MAX     260 /* below = no key: idle reads up to ~212 at full volume, C4 >= 320 */
#define STABLE_READS 3   /* same answer this many reads in a row = real, not a scrape */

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

    same = (now == last) ? same + 1 : 0;
    last = now;
    if (same >= STABLE_READS)
    {
        shown = now;
    }
    return shown;
}
