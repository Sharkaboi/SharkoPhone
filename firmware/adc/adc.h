#pragma once
#include <stdint.h>

/* ADC0 channels on J2 (all "side B"). */
#define ADC_STYLUS 21U /* J2.1  P0_29 */
#define ADC_VOLUME 20U /* J2.3  P0_28 */
#define ADC_TUNE   19U /* J2.5  P0_27 */
#define ADC_CUTOFF 18U /* J2.7  P0_26 */
#define ADC_VIBRATO 16U /* J2.17 P0_24 */

void adc_init(void);

/* One averaged reading: 0 = 0 V ... 4095 = 3.3 V. */
uint16_t adc_read(uint32_t channel);
