#pragma once

/* Push buttons: each switches its pin to GND; the pin's internal pull-up holds it high
 * while released. */
#define BTN_OCT_DOWN (1U << 0) /* P2_0 */
#define BTN_OCT_UP   (1U << 1) /* P0_21 */
#define BTN_SOUND    (1U << 2) /* P3_18 */
#define BTN_DEMO     (1U << 3) /* P0_20: SW2 on the FRDM itself */
#define BTN_PUSH     (1U << 4) /* P0_22: pushing the encoder */
#define BTN_MODE     (1U << 5) /* P2_7 */
#define BTN_SCREEN   (1U << 6) /* P1_7 */

void buttons_init(void);

/* Call every pass (1 ms). Returns the buttons pressed since the last call, once each
 * press has held steady for 20 ms. */
unsigned buttons_pressed(void);
