#include "i2c.h"
#include "fsl_lpi2c.h"
#include "fsl_port.h"
#include "fsl_gpio.h"
#include "fsl_debug_console.h"

static lpi2c_master_handle_t background;
static volatile bool busy, failed;
static uint32_t since; /* when the background sending began */

static void sent(LPI2C_Type *base, lpi2c_master_handle_t *handle, status_t status, void *unused)
{
    failed = status != kStatus_Success;
    busy   = false;
}

void i2c_init(void)
{
    lpi2c_master_config_t cfg;

    /* Hand both pins to FlexComm 5 (pin function 2). Keep their input buffers on: I2C
     * reads its own lines back to see acknowledgements. Pull-ups: 4.7 kOhm on the board. */
    PORT_SetPinMux(PORT1, 16U, kPORT_MuxAlt2); /* SDA */
    PORT_SetPinMux(PORT1, 17U, kPORT_MuxAlt2); /* SCL */
    PORT1->PCR[16] |= PORT_PCR_IBE_MASK;
    PORT1->PCR[17] |= PORT_PCR_IBE_MASK;

    CLOCK_SetClkDiv(kCLOCK_DivFlexcom5Clk, 1U);
    CLOCK_AttachClk(kFRO12M_to_FLEXCOMM5);

    LPI2C_MasterGetDefaultConfig(&cfg);
    cfg.baudRate_Hz = 400000U; /* the screen's and the touch chip's limit: a GIF needs it */
    LPI2C_MasterInit(LPI2C5, &cfg, CLOCK_GetLPFlexCommClkFreq(5U));
    LPI2C_MasterTransferCreateHandle(LPI2C5, &background, sent, NULL);
    NVIC_SetPriority(LP_FLEXCOMM5_IRQn, 2U); /* before USB (3): that can take 40 ms */
}

bool i2c_write(uint8_t addr, uint8_t prefix, const uint8_t *data, size_t len)
{
    lpi2c_master_transfer_t xfer = {
        .slaveAddress   = addr,
        .direction      = kLPI2C_Write,
        .subaddress     = prefix,
        .subaddressSize = 1U,
        .data           = (void *)data,
        .dataSize       = len,
    };
    return LPI2C_MasterTransferBlocking(LPI2C5, &xfer) == kStatus_Success;
}

bool i2c_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    lpi2c_master_transfer_t xfer = {
        .slaveAddress   = addr,
        .direction      = kLPI2C_Read,
        .subaddress     = reg,
        .subaddressSize = 1U,
        .data           = data,
        .dataSize       = len,
    };
    return LPI2C_MasterTransferBlocking(LPI2C5, &xfer) == kStatus_Success;
}

/* The hardware queues a few bytes and interrupts when it has room for more: ~1 % of the
 * processor, where waiting for it by hand took all of it (LEARNING #49). */
void i2c_send(uint8_t addr, uint8_t prefix, const uint8_t *data, size_t len)
{
    lpi2c_master_transfer_t xfer = {
        .slaveAddress   = addr,
        .direction      = kLPI2C_Write,
        .subaddress     = prefix,
        .subaddressSize = 1U,
        .data           = (void *)data,
        .dataSize       = len,
    };
    busy  = true;
    since = DWT->CYCCNT;
    if (LPI2C_MasterTransferNonBlocking(LPI2C5, &background, &xfer) != kStatus_Success)
    {
        sent(LPI2C5, &background, kStatus_Fail, NULL);
    }
}

bool i2c_busy(void)
{
    if (busy && DWT->CYCCNT - since > SystemCoreClock / 50U) /* 20 ms: a stuck bus never reports back */
    {
        LPI2C_MasterTransferAbort(LPI2C5, &background);
        sent(LPI2C5, &background, kStatus_Fail, NULL);
    }
    return busy;
}

bool i2c_failed(void)
{
    return failed;
}

void i2c_scan(void)
{
    PRINTF("I2C devices:");
    for (uint8_t addr = 0x08U; addr < 0x78U; addr++) /* the valid 7-bit address range */
    {
        lpi2c_master_transfer_t xfer = {.slaveAddress = addr, .direction = kLPI2C_Write};
        if (LPI2C_MasterTransferBlocking(LPI2C5, &xfer) == kStatus_Success)
        {
            PRINTF(" 0x%x", addr);
        }
    }
    PRINTF("\r\n");
}

/* A glitch on SCL can make a device lose count mid-byte and keep holding SDA low, waiting
 * for clocks that never come: every later transfer fails. Take the pins back as plain GPIO,
 * clock SCL by hand until SDA is released (a byte + ack needs at most 9), then hand the
 * pins back to the I2C hardware (LEARNING #32). */
void i2c_recover(void)
{
    gpio_pin_config_t in = {kGPIO_DigitalInput, 0U}, out = {kGPIO_DigitalOutput, 1U};

    failed = false;
    LPI2C_MasterDeinit(LPI2C5);
    CLOCK_EnableClock(kCLOCK_Gpio1);
    PORT_SetPinMux(PORT1, 16U, kPORT_MuxAlt0); /* SDA: watch it */
    PORT_SetPinMux(PORT1, 17U, kPORT_MuxAlt0); /* SCL: drive it */
    GPIO_PinInit(GPIO1, 16U, &in);
    GPIO_PinInit(GPIO1, 17U, &out);
    for (int i = 0; i < 9 && !GPIO_PinRead(GPIO1, 16U); i++)
    {
        GPIO_PinWrite(GPIO1, 17U, 0U);
        SDK_DelayAtLeastUs(5U, SystemCoreClock);
        GPIO_PinWrite(GPIO1, 17U, 1U);
        SDK_DelayAtLeastUs(5U, SystemCoreClock);
    }
    i2c_init();
}
