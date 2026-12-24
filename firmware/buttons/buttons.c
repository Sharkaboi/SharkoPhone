#include "buttons.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

static const struct
{
    PORT_Type *port;
    GPIO_Type *gpio;
    uint32_t pin;
} BTN[] = {
    {PORT2, GPIO2, 0U},  /* octave − */
    {PORT0, GPIO0, 21U}, /* octave + */
    {PORT3, GPIO3, 18U}, /* sound */
    {PORT0, GPIO0, 20U}, /* demo: SW2 on the FRDM */
    {PORT0, GPIO0, 22U}, /* encoder push */
    {PORT2, GPIO2, 7U},  /* mode */
    {PORT1, GPIO1, 7U},  /* screen */
};
#define COUNT     (sizeof BTN / sizeof BTN[0])
#define STEADY_MS 20 /* the metal contacts bounce for a few ms when pressed or released */

void buttons_init(void)
{
    /* Plain GPIO (pin function 0), digital input on, internal pull-up. */
    const port_pin_config_t pull_up = {.pullSelect  = kPORT_PullUp,
                                       .mux         = kPORT_MuxAlt0,
                                       .inputBuffer = kPORT_InputBufferEnable};
    const gpio_pin_config_t input   = {kGPIO_DigitalInput, 0U};

    CLOCK_EnableClock(kCLOCK_Port0);
    CLOCK_EnableClock(kCLOCK_Port1);
    CLOCK_EnableClock(kCLOCK_Port2);
    CLOCK_EnableClock(kCLOCK_Port3);
    CLOCK_EnableClock(kCLOCK_Gpio0);
    CLOCK_EnableClock(kCLOCK_Gpio1);
    CLOCK_EnableClock(kCLOCK_Gpio2);
    CLOCK_EnableClock(kCLOCK_Gpio3);
    for (unsigned i = 0; i < COUNT; i++)
    {
        PORT_SetPinConfig(BTN[i].port, BTN[i].pin, &pull_up);
        GPIO_PinInit(BTN[i].gpio, BTN[i].pin, &input);
    }
}

static volatile unsigned pressed;

void buttons_tick(void)
{
    static unsigned down;     /* settled state: bit set = held */
    static uint8_t odd[COUNT]; /* ms the pin has disagreed with the settled state */

    for (unsigned i = 0; i < COUNT; i++)
    {
        unsigned now = GPIO_PinRead(BTN[i].gpio, BTN[i].pin) == 0U; /* low = pressed */
        odd[i]       = (now != ((down >> i) & 1U)) ? odd[i] + 1 : 0;
        if (odd[i] >= STEADY_MS)
        {
            down ^= 1U << i;
            odd[i] = 0;
            pressed |= now << i;
        }
    }
}

unsigned buttons_pressed(void)
{
    return __atomic_exchange_n(&pressed, 0U, __ATOMIC_RELAXED); /* read and clear in one go: the timer writes it too */
}
