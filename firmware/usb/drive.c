#include "usb/device.h"
#include "sd/sd.h"
#include "ff.h"
#include "diskio.h"
#include "usb_device_msc.h"

#define BLOCK 512U
#define CARD_IN  0x81U /* endpoint 1, to the computer */
#define CARD_OUT 0x02U /* endpoint 2, from the computer */

static uint32_t blocks;  /* on the card; 0 = no card */
static bool ejected;
USB_DMA_NONINIT_DATA_ALIGN(4) static uint8_t piece[32 * 1024]; /* big pieces: the card is slow to start, not to go on */

USB_DMA_INIT_DATA_ALIGN(4) uint8_t drive_descriptor[] = {
    9, USB_DESCRIPTOR_TYPE_CONFIGURE, U16(9 + 9 + 7 + 7), 1, 1, 0, 0x80, 250, /* 1 interface; 500 mA */
    9, USB_DESCRIPTOR_TYPE_INTERFACE, 0, 0, 2, 0x08, 0x06, 0x50, 0,           /* mass storage, SCSI commands, bulk */
    7, USB_DESCRIPTOR_TYPE_ENDPOINT, CARD_IN, USB_ENDPOINT_BULK, U16(512), 0,
    7, USB_DESCRIPTOR_TYPE_ENDPOINT, CARD_OUT, USB_ENDPOINT_BULK, U16(512), 0};

USB_DMA_INIT_DATA_ALIGN(4) static usb_device_inquiry_data_fromat_struct_t name = {
    0x00, 0x80, 0x04, 0x02, USB_DEVICE_MSC_UFI_ADDITIONAL_LENGTH, {0}, /* a removable disk */
    "Sharko", "SharkoPhone card", "1"};
USB_DMA_INIT_DATA_ALIGN(4) static usb_device_mode_parameters_header_struct_t writable;

void drive_open(void)
{
    blocks  = sd_blocks();
    ejected = false;
}

/* Tell the computer the last transfer went wrong: the library ignores our return value. */
static void failed(usb_device_msc_struct_t *drive)
{
    drive->mscCsw->cswStatus                        = USB_DEVICE_MSC_COMMAND_FAILED;
    drive->mscUfi.requestSense->senseKey            = USB_DEVICE_MSC_UFI_MEDIUM_ERROR;
    drive->mscUfi.requestSense->additionalSenseCode = USB_DEVICE_MSC_UFI_UNRECOVERED_READ_ERROR;
}

/* Runs in the USB interrupt: the computer asks for blocks or sends some. */
static usb_status_t request(class_handle_t handle, uint32_t event, void *param)
{
    usb_device_lba_app_struct_t *data              = param;
    usb_device_ufi_app_struct_t *command           = param;
    usb_device_capacity_information_struct_t *size = param;
    usb_device_lba_information_struct_t *disks     = param;

    switch (event)
    {
    case kUSB_DeviceMscEventReadRequest:
        data->buffer = piece;
        if (disk_read(0U, piece, data->offset, data->size / BLOCK) != RES_OK)
        {
            failed(handle);
        }
        break;
    case kUSB_DeviceMscEventWriteRequest:
        data->buffer = piece;
        break;
    case kUSB_DeviceMscEventWriteResponse: /* size 0 = the transfer was broken off */
        if (data->size && disk_write(0U, data->buffer, data->offset, data->size / BLOCK) != RES_OK)
        {
            failed(handle);
        }
        break;
    case kUSB_DeviceMscEventGetLbaInformation:
        disks->logicalUnitNumberSupported = 1U;
        disks->logicalUnitInformations[0] =
            (usb_device_logical_unit_information_struct_t){blocks, BLOCK, sizeof piece, sizeof piece};
        break;
    case kUSB_DeviceMscEventReadCapacity:
    case kUSB_DeviceMscEventReadFormatCapacity:
        size->lengthOfEachLba        = BLOCK;
        size->totalLbaNumberSupports = blocks;
        break;
    case kUSB_DeviceMscEventTestUnitReady:
        if (blocks == 0U || ejected)
        {
            command->requestSense->senseKey            = USB_DEVICE_MSC_UFI_NOT_READY;
            command->requestSense->additionalSenseCode = USB_DEVICE_MSC_UFI_ASC_MEDIUM_NOT_PRESENT;
        }
        break;
    case kUSB_DeviceMscEventStopEjectMedia:
        ejected = !(command->cbwcb[4] & 1U); /* "Eject" in Windows */
        break;
    case kUSB_DeviceMscEventInquiry:
        command->buffer = (uint8_t *)&name;
        command->size   = sizeof name;
        break;
    case kUSB_DeviceMscEventModeSense:
        command->buffer = (uint8_t *)&writable;
        command->size   = sizeof writable;
        break;
    case kUSB_DeviceMscEventReadResponse:
    case kUSB_DeviceMscEventModeSelectResponse:
    case kUSB_DeviceMscEventRequestSense:
        break;
    default:
        return kStatus_USB_InvalidRequest;
    }
    return kStatus_USB_Success;
}

/* The same description again, in the form the SDK's library wants. */
static usb_device_endpoint_struct_t endpoints[] = {{CARD_IN, USB_ENDPOINT_BULK, 512U, 0U},
                                                   {CARD_OUT, USB_ENDPOINT_BULK, 512U, 0U}};
static usb_device_interface_struct_t setting[]    = {{0U, {2U, endpoints}, NULL}};
static usb_device_interfaces_struct_t interface[] = {{0x08U, 0x06U, 0x50U, 0U, setting, 1U}};
static usb_device_interface_list_t interfaces[]   = {{1U, interface}};
static usb_device_class_struct_t storage          = {interfaces, kUSB_DeviceClassTypeMsc, 1U};
usb_device_class_config_struct_t drive_class[]    = {{request, NULL, &storage}};
