#pragma GCC optimize("O2") /* usb_sound() runs in the audio interrupt */
#include "usb/usb_mode.h"
#include "usb/device.h"
#include "audio/audio.h"
#include "usb_device_audio.h"

/* USB audio class 2: Windows 10+, macOS, Linux and phones know it without a driver. Sound
 * travels in one packet per ms, 32 samples each at our 32 kHz.
 *
 * Two clocks never agree exactly: "1 ms" is the computer's, "32 kHz" ours. Towards the computer
 * we now and then send 31 or 33. From it, we ask: the feedback endpoint tells it how many
 * samples we want per packet (LEARNING #45). */
#define PLAY_OUT 0x01U /* endpoint 1: the computer's sound, stereo */
#define FEEDBACK 0x81U
#define REC_IN   0x82U /* endpoint 2: our sound, mono */
#define MOST     40U   /* samples a packet may hold */
#define NORMAL   32U   /* samples it does hold, give or take one */
#define WAITING  96U   /* samples kept waiting in each direction: 3 ms */
#define RING     512U

#define CLOCK 1 /* the parts of the sound card, as numbers the descriptor refers to */
#define USB_TO_US 2
#define SPEAKER 3
#define SYNTH 4
#define US_TO_USB 5

#define TERMINAL_IN(id, type, channels, places) 17, 0x24, 0x02, id, U16(type), 0, CLOCK, channels, places, 0, 0, 0, 0, U16(0), 0
#define TERMINAL_OUT(id, type, from) 12, 0x24, 0x03, id, U16(type), 0, from, CLOCK, U16(0), 0
#define INTERFACE(number, setting, endpoints, kind) 9, USB_DESCRIPTOR_TYPE_INTERFACE, number, setting, endpoints, 0x01, kind, 0x20, 0
#define PCM16(terminal, channels, places) 16, 0x24, 0x01, terminal, 0, 1, 1, 0, 0, 0, channels, places, 0, 0, 0, 0, 6, 0x24, 0x02, 1, 2, 16
#define ENDPOINT(address, kind, size) 7, USB_DESCRIPTOR_TYPE_ENDPOINT, address, kind, U16(size), HIGH_SPEED_1_MS
#define STREAM 8, 0x25, 0x01, 0, 0, 0, U16(0)

USB_DMA_INIT_DATA_ALIGN(4) uint8_t sound_descriptor[] = {
    9, USB_DESCRIPTOR_TYPE_CONFIGURE, U16(9 + 8 + 9 + 75 + 9 + 9 + 22 + 7 + 8 + 7 + 9 + 9 + 22 + 7 + 8), 3, 1, 0, 0x80, 250,
    8, 0x0B, 0, 3, 0x01, 0x00, 0x20, 0, /* interfaces 0-2 are one sound card, audio class 2 */

    INTERFACE(0, 0, 0, 0x01),                              /* its parts and how they connect */
    9, 0x24, 0x01, U16(0x0200), 0x09, U16(75), 0,          /* a musical instrument */
    8, 0x24, 0x0A, CLOCK, 0x01, 0x01, 0, 0,                /* one fixed clock, which can be asked for its rate */
    TERMINAL_IN(USB_TO_US, 0x0101, 2, 0x03), TERMINAL_OUT(SPEAKER, 0x0301, USB_TO_US),
    TERMINAL_IN(SYNTH, 0x0603, 1, 0x00), TERMINAL_OUT(US_TO_USB, 0x0101, SYNTH), /* a line input: no voice clean-up */

    INTERFACE(1, 0, 0, 0x02), INTERFACE(1, 1, 2, 0x02), /* the computer plays: setting 0 = silent, 1 = on */
    PCM16(USB_TO_US, 2, 0x03), ENDPOINT(PLAY_OUT, 0x05, MOST * 4), STREAM, ENDPOINT(FEEDBACK, 0x11, 4),

    INTERFACE(2, 0, 0, 0x02), INTERFACE(2, 1, 1, 0x02), /* the computer records */
    PCM16(US_TO_USB, 1, 0x00), ENDPOINT(REC_IN, 0x05, MOST * 2), STREAM};

/* Rings between the audio interrupt and the USB interrupt; place = count % RING. */
static int16_t play[RING], rec[RING];
static volatile uint32_t play_wrote, play_read, rec_wrote, rec_read;
static volatile bool playing;

float usb_sound(float ours)
{
    rec[rec_wrote % RING] = (int16_t)(ours * 32767.0f);
    rec_wrote++;
    playing = playing && play_wrote != play_read; /* run dry: wait until 3 ms are there again */
    return playing ? play[play_read++ % RING] / 32768.0f : 0.0f;
}

static void send_ours(void)
{
    USB_DMA_NONINIT_DATA_ALIGN(4) static int16_t packet[MOST];
    uint32_t waiting = rec_wrote - rec_read;
    uint32_t n       = NORMAL + (waiting > WAITING) - (waiting < WAITING);
    for (uint32_t i = 0; i < n; i++)
    {
        packet[i] = rec[rec_read++ % RING];
    }
    USB_DeviceAudioSend(sound_class[1].classHandle, REC_IN, (uint8_t *)packet, n * 2U);
}

USB_DMA_NONINIT_DATA_ALIGN(4) static int16_t arrived[MOST][2];

static void receive(void)
{
    USB_DeviceAudioRecv(sound_class[0].classHandle, PLAY_OUT, (uint8_t *)arrived, sizeof arrived);
}

static void keep(uint32_t n)
{
    for (uint32_t i = 0; i < n && play_wrote - play_read < RING; i++)
    {
        play[play_wrote % RING] = (int16_t)((arrived[i][0] + arrived[i][1]) / 2); /* one speaker */
        play_wrote++;
    }
    playing = playing || play_wrote - play_read >= WAITING;
}

/* 32 samples per packet, a little more when too few are waiting, a little less when too many. */
static void send_feedback(void)
{
    USB_DMA_NONINIT_DATA_ALIGN(4) static int32_t wanted; /* in 65536ths */
    int32_t missing = (int32_t)WAITING - (int32_t)(play_wrote - play_read);
    wanted          = (int32_t)NORMAL * 65536 + MIN(MAX(missing * 512, -65536), 65536);
    USB_DeviceAudioSend(sound_class[0].classHandle, FEEDBACK, (uint8_t *)&wanted, 4U);
}

void sound_stream(int interface, bool start)
{
    if (interface == 1 && start)
    {
        playing   = false;
        play_read = play_wrote;
        receive();
        send_feedback();
    }
    if (interface == 2 && start)
    {
        rec_read = rec_wrote - WAITING;
        send_ours();
    }
}

/* Runs in the USB interrupt: a packet has gone or come, or the computer asks about the clock. */
static usb_status_t request(class_handle_t handle, uint32_t event, void *param)
{
    static uint32_t rate = AUDIO_RATE;
    static uint8_t valid = 1U;
    static struct __PACKED { uint16_t count; uint32_t min, max, step; } rates = {1U, AUDIO_RATE, AUDIO_RATE, 0U};
    usb_device_control_request_struct_t *ask           = param;
    usb_device_endpoint_callback_message_struct_t *sent = param;

    switch (event)
    {
    case kUSB_DeviceAudioEventStreamSendResponse:
    case kUSB_DeviceAudioEventStreamRecvResponse:
        if (sent->length == USB_CANCELLED_TRANSFER_LENGTH) /* the computer stopped */
        {
            break;
        }
        if (event == kUSB_DeviceAudioEventStreamRecvResponse)
        {
            keep(sent->length / 4U);
            receive();
        }
        else if (handle == sound_class[0].classHandle)
        {
            send_feedback();
        }
        else
        {
            send_ours();
        }
        break;
    case USB_DEVICE_AUDIO_CS_GET_CUR_SAMPLING_FREQ_CONTROL:
        ask->buffer = (uint8_t *)&rate;
        ask->length = sizeof rate;
        break;
    case USB_DEVICE_AUDIO_CS_GET_RANGE_SAMPLING_FREQ_CONTROL:
        ask->buffer = (uint8_t *)&rates;
        ask->length = sizeof rates;
        break;
    case USB_DEVICE_AUDIO_CS_GET_CUR_CLOCK_VALID_CONTROL:
        ask->buffer = &valid;
        ask->length = 1U;
        break;
    default:
        return kStatus_USB_InvalidRequest;
    }
    return kStatus_USB_Success;
}

/* The same description again, in the form the SDK's library wants: it treats playing and
 * recording as two devices that share interface 0. */
static usb_device_audio_entity_struct_t clock[]    = {{CLOCK, USB_DESCRIPTOR_SUBTYPE_AUDIO_CONTROL_CLOCK_SOURCE_UNIT, 0U}};
static usb_device_audio_entities_struct_t parts    = {clock, 1U};
static usb_device_interface_struct_t control[]     = {{0U, {0U, NULL}, &parts}};
static usb_device_endpoint_struct_t play_ends[]    = {{PLAY_OUT, USB_ENDPOINT_ISOCHRONOUS, MOST * 4U, HIGH_SPEED_1_MS},
                                                      {FEEDBACK, USB_ENDPOINT_ISOCHRONOUS, 4U, HIGH_SPEED_1_MS}};
static usb_device_endpoint_struct_t rec_ends[]     = {{REC_IN, USB_ENDPOINT_ISOCHRONOUS, MOST * 2U, HIGH_SPEED_1_MS}};
static usb_device_interface_struct_t play_set[]    = {{0U, {0U, NULL}, NULL}, {1U, {2U, play_ends}, NULL}};
static usb_device_interface_struct_t rec_set[]     = {{0U, {0U, NULL}, NULL}, {1U, {1U, rec_ends}, NULL}};
static usb_device_interfaces_struct_t play_faces[] = {{0x01U, 0x01U, 0x20U, 0U, control, 1U}, {0x01U, 0x02U, 0x20U, 1U, play_set, 2U}};
static usb_device_interfaces_struct_t rec_faces[]  = {{0x01U, 0x01U, 0x20U, 0U, control, 1U}, {0x01U, 0x02U, 0x20U, 2U, rec_set, 2U}};
static usb_device_interface_list_t play_list[]     = {{2U, play_faces}};
static usb_device_interface_list_t rec_list[]      = {{2U, rec_faces}};
static usb_device_class_struct_t play_class        = {play_list, kUSB_DeviceClassTypeAudio, 1U};
static usb_device_class_struct_t rec_class         = {rec_list, kUSB_DeviceClassTypeAudio, 1U};
usb_device_class_config_struct_t sound_class[]     = {{request, NULL, &play_class}, {request, NULL, &rec_class}};
