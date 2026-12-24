#include "inputs.h"
#include "adc/adc.h"
#include "buttons/buttons.h"
#include "encoder/encoder.h"
#include "keys/keys.h"
#include "fsl_common.h"

static volatile float position[KNOBS] = {[KNOB_TUNE] = 0.5f, [KNOB_CUTOFF] = 1.0f};
static volatile uint32_t ms;

void inputs_init(void)
{
    adc_init();
    buttons_init();
    encoder_init();
    SysTick_Config(SystemCoreClock / 1000U);
    NVIC_SetPriority(SysTick_IRQn, 2U); /* after the audio (0), before USB (3): that can take 40 ms */
}

void SysTick_Handler(void)
{
    static const uint32_t CHANNEL[KNOBS] = {ADC_VOLUME, ADC_TUNE, ADC_CUTOFF, ADC_VIBRATO};
    int i = ms++ % KNOBS; /* one knob a time */

    keys_tick(adc_read(ADC_STYLUS));
    /* Smoothed over ~80 ms: a turning wiper skips along its track, and each skip read raw would
     * be a jump (a click in loudness, a blip in pitch). */
    position[i] += (adc_read(CHANNEL[i]) / 4095.0f - position[i]) / 20.0f;
    /* The ADC's sampling capacitor still holds the knob's voltage. Dump it onto the stylus node
     * now: the pull-down drains it before the next reading (LEARNING #30). */
    adc_read(ADC_STYLUS);
    buttons_tick();
    encoder_tick();
}

void inputs_wait(void)
{
    uint32_t now = ms;
    while (now == ms)
    {
        __WFI(); /* stop the processor until any interrupt */
    }
}

float knob(int which)
{
    return position[which];
}
