#include "encoder.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

static volatile int clicks; /* total since boot */

void encoder_init(void)
{
    const port_pin_config_t pull_up = {.pullSelect  = kPORT_PullUp,
                                       .mux         = kPORT_MuxAlt0,
                                       .inputBuffer = kPORT_InputBufferEnable};
    const gpio_pin_config_t input   = {kGPIO_DigitalInput, 0U};

    CLOCK_EnableClock(kCLOCK_Port0);
    CLOCK_EnableClock(kCLOCK_Port3);
    CLOCK_EnableClock(kCLOCK_Gpio0);
    CLOCK_EnableClock(kCLOCK_Gpio3);
    PORT_SetPinConfig(PORT0, 23U, &pull_up);
    PORT_SetPinConfig(PORT3, 14U, &pull_up);
    GPIO_PinInit(GPIO0, 23U, &input);
    GPIO_PinInit(GPIO3, 14U, &input);
    SysTick_Config(SystemCoreClock / 1000U); /* look 1000 times a second */
    NVIC_SetPriority(SysTick_IRQn, 2U);      /* after the audio (0), before USB (3): that can take 40 ms */
}

/* Two switches, a quarter cycle apart, open and close once per click; which one moves first
 * tells the direction (LEARNING #39). Each step to a neighbouring state counts a quarter
 * turn; a bouncing contact steps back and forth and cancels itself out. Between clicks both
 * switches rest open (3): there a click is counted and leftovers are dropped. */
void SysTick_Handler(void)
{
    static const int8_t QUARTER[4][4] = {{0, -1, 1, 0}, {1, 0, 0, -1}, {-1, 0, 0, 1}, {0, 1, -1, 0}}; /* [was][now] */
    static uint32_t was = 3U;
    static int quarters;
    uint32_t now = GPIO_PinRead(GPIO0, 23U) << 1 | GPIO_PinRead(GPIO3, 14U);

    quarters += QUARTER[was][now];
    was = now;
    if (now == 3U)
    {
        clicks += (quarters >= 2) - (quarters <= -2);
        quarters = 0;
    }
}

int encoder_turned(void)
{
    static int seen;
    int total = clicks, turned = total - seen;
    seen = total;
    return turned;
}
