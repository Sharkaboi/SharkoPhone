#include "led.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

/* Red P4_18, green P4_19, blue P4_17. Each colour lights when its pin is driven low:
 * the LED's other end sits at 3.3 V, so current flows only toward a low pin. */
#define R (1U << 18)
#define G (1U << 19)
#define B (1U << 17)

/* A rainbow from C; sharps share their letter's colour. Three on/off channels mix into
 * 7 colours: red, yellow, green, cyan, blue, magenta, white. */
static const uint32_t COLOUR[12] = {
    R,     R,         /* C  C# */
    R | G, R | G,     /* D  D# */
    G,                /* E     */
    G | B, G | B,     /* F  F# */
    B,     B,         /* G  G# */
    R | B, R | B,     /* A  A# */
    R | G | B,        /* B     */
};

void led_init(void)
{
    const gpio_pin_config_t off = {kGPIO_DigitalOutput, 1U};

    CLOCK_EnableClock(kCLOCK_Port4);
    CLOCK_EnableClock(kCLOCK_Gpio4);
    for (uint32_t pin = 17U; pin <= 19U; pin++)
    {
        PORT_SetPinMux(PORT4, pin, kPORT_MuxAlt0); /* plain GPIO */
        GPIO_PinInit(GPIO4, pin, &off);
    }
}

void led_note(int key)
{
    GPIO_PortSet(GPIO4, R | G | B); /* all off */
    if (key)
    {
        GPIO_PortClear(GPIO4, COLOUR[(key - 1) % 12]);
    }
}
