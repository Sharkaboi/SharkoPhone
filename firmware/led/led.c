#include "led.h"
#include "fsl_clock.h"
#include "fsl_port.h"
#include "fsl_reset.h"

/* Blue P4_17, red P4_18, green P4_19 are outputs 1..3 of hardware timer 3. The timer switches them
 * by itself: low (= lit, the LED's other end sits at 3.3 V) from the start of each period until the
 * count reaches the output's match value. A longer on-time looks brighter (LEARNING #53). */
#define PERIOD 480U /* of 12 MHz = 25 kHz: too fast to see, and above hearing if it leaks into the audio */

enum { B = 1, R = 2, G = 3 };
#define ON(c) (1U << (c))

/* On-times that mix to white, not to a cold blue-green: at equal ones green and blue outshine red. */
static const uint16_t LEVEL[] = {[B] = 110U, [R] = 240U, [G] = 145U};

/* A rainbow from C; sharps share their letter's colour. */
static const uint8_t COLOUR[12] = {
    ON(R),         ON(R),         /* C  C# */
    ON(R) | ON(G), ON(R) | ON(G), /* D  D# */
    ON(G),                        /* E     */
    ON(G) | ON(B), ON(G) | ON(B), /* F  F# */
    ON(B),         ON(B),         /* G  G# */
    ON(R) | ON(B), ON(R) | ON(B), /* A  A# */
    ON(R) | ON(G) | ON(B),        /* B     */
};

void led_init(void)
{
    CLOCK_EnableClock(kCLOCK_Port4);
    CLOCK_AttachClk(kFRO12M_to_CTIMER3);
    CLOCK_SetClkDiv(kCLOCK_DivCtimer3Clk, 1U);
    CLOCK_EnableClock(kCLOCK_Timer3);
    RESET_PeripheralReset(kCTIMER3_RST_SHIFT_RSTn);
    CTIMER3->MR[0] = PERIOD - 1U;            /* start over here */
    CTIMER3->MCR   = CTIMER_MCR_MR0R_MASK;
    CTIMER3->PWMC  = ON(B) | ON(R) | ON(G);
    CTIMER3->TCR   = CTIMER_TCR_CEN_MASK;
    for (int c = B; c <= G; c++)
    {
        PORT_SetPinMux(PORT4, 16U + c, kPORT_MuxAlt4); /* the timer drives the pin */
    }
}

void led_note(int key)
{
    unsigned on = key ? COLOUR[(key - 1) % 12] : 0U;
    for (int c = B; c <= G; c++)
    {
        CTIMER3->MR[c] = on & ON(c) ? LEVEL[c] : 0U; /* 0 = off all the time */
    }
}
