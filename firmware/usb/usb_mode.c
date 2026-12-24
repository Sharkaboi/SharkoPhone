#include "usb/usb_mode.h"
#include "usb/device.h"
#include "samples/samples.h"
#include "board.h"
#include "fsl_device_registers.h"
#include "usb_device_ch9.h"
#include "usb_phy.h"
#include <string.h>

#define SOCKET kUSB_ControllerEhci0

/* 1209:0001 and :0002 are numbers that pid.codes sets aside for private projects. Each mode
 * needs its own, because Windows remembers what a number was. */
USB_DMA_INIT_DATA_ALIGN(4) static uint8_t about[] = {
    18, USB_DESCRIPTOR_TYPE_DEVICE, U16(0x0200), 0xEF, 0x02, 0x01, 64, U16(0x1209), U16(0x0001), U16(0x0100),
    1, 2, 3, /* TEXT[] below */
    1};
static const char *const TEXT[] = {"", "Sharkaboi", "SharkoPhone", "000000000001"};
static uint8_t *const DESCRIPTOR[] = {[USB_SYNTH] = sound_descriptor, [USB_COPY] = drive_descriptor};

static usb_device_handle device;
static int now = -1;

/* The computer's questions when it finds a new device: what are you, what are you called? */
static usb_status_t answer(usb_device_handle handle, uint32_t event, void *param)
{
    switch (event)
    {
    case kUSB_DeviceEventGetDeviceDescriptor:
    {
        usb_device_get_device_descriptor_struct_t *ask = param;
        ask->buffer = about;
        ask->length = sizeof about;
        return kStatus_USB_Success;
    }
    case kUSB_DeviceEventGetConfigurationDescriptor:
    {
        usb_device_get_configuration_descriptor_struct_t *ask = param;
        ask->buffer = DESCRIPTOR[now];
        ask->length = ask->buffer[2] | ask->buffer[3] << 8;
        return kStatus_USB_Success;
    }
    case kUSB_DeviceEventGetStringDescriptor:
    {
        USB_DMA_NONINIT_DATA_ALIGN(4) static uint16_t text[32];
        usb_device_get_string_descriptor_struct_t *ask = param;
        if (ask->stringIndex >= ARRAY_SIZE(TEXT))
        {
            return kStatus_USB_InvalidRequest;
        }
        const char *s = TEXT[ask->stringIndex];
        size_t len    = strlen(s);
        for (size_t i = 0; i < len; i++)
        {
            text[1 + i] = (uint8_t)s[i]; /* USB text is 16 bits a letter */
        }
        if (ask->stringIndex == 0U)
        {
            text[1] = 0x0409U; /* number 0 lists the languages: US English */
            len     = 1U;
        }
        text[0]     = (uint16_t)(USB_DESCRIPTOR_TYPE_STRING << 8 | (2U + 2U * len));
        ask->buffer = (uint8_t *)text;
        ask->length = 2U + 2U * len;
        return kStatus_USB_Success;
    }
    case kUSB_DeviceEventSetInterface:
        if (now == USB_SYNTH)
        {
            sound_stream(*(uint16_t *)param >> 8, *(uint16_t *)param & 0xFFU);
        }
        return kStatus_USB_Success;
    case kUSB_DeviceEventBusReset:
    case kUSB_DeviceEventSetConfiguration:
        return kStatus_USB_Success;
    default:
        return kStatus_USB_InvalidRequest;
    }
}

static usb_device_class_config_list_struct_t PLUG[] = {[USB_SYNTH] = {sound_class, answer, 2U},
                                                       [USB_COPY]  = {drive_class, answer, 1U}};

/* 480 million bits a second need an exact clock: the board's 24 MHz crystal, already running
 * for the audio. The transceiver multiplies it by 20. */
static void power_up(void)
{
    usb_phy_config_struct_t line = {BOARD_USB_PHY_D_CAL, BOARD_USB_PHY_TXCAL45DP, BOARD_USB_PHY_TXCAL45DM};
    SYSCON->CLOCK_CTRL |= SYSCON_CLOCK_CTRL_CLKIN_ENA_MASK | SYSCON_CLOCK_CTRL_CLKIN_ENA_FM_USBH_LPT_MASK;
    CLOCK_EnableClock(kCLOCK_UsbHs);
    CLOCK_EnableClock(kCLOCK_UsbHsPhy);
    CLOCK_EnableUsbhsPhyPllClock(kCLOCK_Usbphy480M, BOARD_XTAL0_CLK_HZ);
    CLOCK_EnableUsbhsClock();
    USB_EhciPhyInit(SOCKET, BOARD_XTAL0_CLK_HZ, &line);
    NVIC_SetPriority(USB1_HS_IRQn, 3U); /* after the audio (0) and the encoder (2) */
}

void USB1_HS_IRQHandler(void)
{
    USB_DeviceEhciIsrFunction(device);
}

void usb_mode(int mode)
{
    if (mode == now)
    {
        return;
    }
    if (now < 0)
    {
        power_up();
    }
    else
    {
        USB_DeviceStop(device); /* the computer sees the plug pulled */
        DisableIRQ(USB1_HS_IRQn);
        USB_DeviceClassDeinit(SOCKET);
    }
    now       = mode;
    about[10] = 1U + mode;
    if (mode == USB_COPY)
    {
        samples_stop();
        drive_open();
    }
    USB_DeviceClassInit(SOCKET, &PLUG[mode], &device);
    EnableIRQ(USB1_HS_IRQn);
    SDK_DelayAtLeastUs(50000U, SystemCoreClock); /* long enough for the computer to notice */
    USB_DeviceRun(device);
}

bool usb_copying(void)
{
    return now == USB_COPY;
}
