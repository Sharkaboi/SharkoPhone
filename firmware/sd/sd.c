#pragma GCC optimize("O2") /* clips stream while playing: speed counts */
#include "sd.h"
#include <string.h>
#include <strings.h>
#include "diskio.h"
#include "fsl_debug_console.h"
#include "fsl_gpio.h"
#include "fsl_lpspi.h"
#include "fsl_port.h"

#define CS 3U /* P1_3, driven by hand: it must stay low for a whole command and its answer */

static bool by_block; /* cards above 2 GB are addressed in 512-byte blocks, older ones in bytes */

static void speed(uint32_t hz)
{
    lpspi_master_config_t cfg;
    LPSPI_MasterGetDefaultConfig(&cfg);
    cfg.baudRate                      = hz;
    cfg.pcsToSckDelayInNanoSec        = 0U; /* no pauses around each byte: the defaults */
    cfg.lastSckToPcsDelayInNanoSec    = 0U; /* tripled the time of a transfer */
    cfg.betweenTransferDelayInNanoSec = 0U;
    LPSPI_MasterInit(LPSPI3, &cfg, CLOCK_GetLPFlexCommClkFreq(3U));
}

/* SPI always swaps: a byte goes out for every byte that comes in. out = NULL sends 0xFF, in = NULL throws the answer away. */
static void swap(const uint8_t *out, uint8_t *in, size_t len)
{
    /* Not the SDK's blocking transfer: when the audio interrupt cuts in, that can return with
     * bytes still on their way, and then silently skips the next transfer. */
    size_t sent = 0U, back = 0U;
    while (back < len)
    {
        if (sent < len && sent - back < 4U) /* the chip queues 4 each way */
        {
            LPSPI_WriteData(LPSPI3, out ? out[sent] : 0xFFU);
            sent++;
        }
        if (LPSPI_GetRxFifoCount(LPSPI3) > 0U)
        {
            uint8_t b = (uint8_t)LPSPI_ReadData(LPSPI3);
            if (in)
            {
                in[back] = b;
            }
            back++;
        }
    }
}

static uint8_t get(void)
{
    uint8_t b;
    swap(NULL, &b, 1U);
    return b;
}

static void select(bool on)
{
    GPIO_PinWrite(GPIO1, CS, !on);
    get(); /* the card reacts to CS on the next clocks */
}

/* Read until the wanted byte arrives, for up to ~200 ms. */
static bool wait_for(uint8_t wanted)
{
    for (int i = 0; i < 20000; i++)
    {
        if (get() == wanted)
        {
            return true;
        }
        SDK_DelayAtLeastUs(10U, SystemCoreClock);
    }
    return false;
}

/* Writing keeps the card busy, for longer than any read: up to ~0.6 s. */
static bool stored(void)
{
    return wait_for(0xFFU) || wait_for(0xFFU) || wait_for(0xFFU);
}

/* Returns the card's status byte: 0 = ready, 1 = still starting up, 0xFF = no answer. */
static uint8_t command(uint8_t cmd, uint32_t arg)
{
    /* Checksums are only checked for commands 0 and 8, so theirs are fixed. */
    uint8_t frame[] = {0x40U | cmd, arg >> 24, arg >> 16, arg >> 8, arg, cmd == 0U ? 0x95U : 0x87U};
    uint8_t r       = 0xFFU;
    if (cmd != 12U)
    {
        wait_for(0xFFU); /* a busy card holds the line low */
    }
    swap(frame, NULL, sizeof frame);
    if (cmd == 12U)
    {
        get(); /* one leftover data byte */
    }
    for (int i = 0; i < 10 && r & 0x80U; i++)
    {
        r = get();
    }
    return r;
}

/* Wake the card into SPI mode (SD Physical Layer spec, chapter 7). */
static bool start(void)
{
    uint8_t answer[4];
    uint8_t r = 0xFFU;
    for (int i = 0; i < 5 && r != 1U; i++)
    {
        r = command(0U, 0U); /* reset */
    }
    if (r != 1U)
    {
        return false;
    }
    bool modern = command(8U, 0x1AAU) == 1U; /* "3.3 V?", unknown to cards from before 2006 */
    if (modern)
    {
        swap(NULL, answer, 4U);
    }
    for (int ms = 0; ms < 1000 && r != 0U; ms++)
    {
        command(55U, 0U);
        r = command(41U, modern ? 1UL << 30 : 0U); /* start up; big cards are welcome */
        SDK_DelayAtLeastUs(1000U, SystemCoreClock);
    }
    if (r != 0U || command(58U, 0U) != 0U)
    {
        return false;
    }
    swap(NULL, answer, 4U);
    by_block = answer[0] & 0x40U;
    return by_block || command(16U, 512U) == 0U;
}

/* What FatFs asks of a drive: start it, read blocks. */
DSTATUS disk_initialize(BYTE drive)
{
    (void)drive;
    CLOCK_SetClkDiv(kCLOCK_DivFrohfClk, 2U); /* 48 MHz / 2; SPI runs at half of that at most */
    CLOCK_SetClkDiv(kCLOCK_DivFlexcom3Clk, 1U);
    CLOCK_AttachClk(kFRO_HF_DIV_to_FLEXCOMM3);
    for (uint32_t pin = 0U; pin < 3U; pin++)
    {
        PORT_SetPinMux(PORT1, pin, kPORT_MuxAlt2);
        PORT1->PCR[pin] |= PORT_PCR_IBE_MASK;
    }
    PORT1->PCR[2] |= PORT_PCR_PE_MASK | PORT_PCR_PS_MASK; /* MISO reads 1 with no card */
    gpio_pin_config_t high = {kGPIO_DigitalOutput, 1U};
    GPIO_PinInit(GPIO1, CS, &high);

    speed(400000U); /* the most a card accepts while starting */
    for (int i = 0; i < 10; i++)
    {
        get(); /* it needs 74 clocks before the first command */
    }
    select(true);
    bool ok = start();
    select(false);
    speed(12000000U); /* cards allow 25 MHz; this leaves margin for 20 cm jumpers */
    return ok ? 0U : STA_NOINIT;
}

DSTATUS disk_status(BYTE drive)
{
    (void)drive;
    return 0U; /* a missing card shows up as a failed read */
}

DRESULT disk_read(BYTE drive, BYTE *buf, LBA_t block, UINT count)
{
    (void)drive;
    uint8_t checksum[2];
    bool many = count > 1U;

    select(true);
    bool ok = command(many ? 18U : 17U, by_block ? block : block * 512U) == 0U;
    for (; ok && count > 0U; count--, buf += 512)
    {
        ok = wait_for(0xFEU); /* marks the start of a block */
        swap(NULL, buf, 512U);
        swap(NULL, checksum, 2U);
    }
    if (many)
    {
        command(12U, 0U); /* stop */
    }
    select(false);
    return ok ? RES_OK : RES_ERROR;
}

/* Command 25, many blocks: the card prepares once, not once per block. */
DRESULT disk_write(BYTE drive, const BYTE *buf, LBA_t block, UINT count)
{
    (void)drive;
    static const uint8_t next = 0xFCU, stop = 0xFDU, checksum[2] = {0xFFU, 0xFFU};
    select(true);
    bool ok = command(25U, by_block ? block : block * 512U) == 0U;
    get(); /* the card wants a byte's pause before the data */
    for (; ok && count > 0U; count--, buf += 512)
    {
        swap(&next, NULL, 1U);
        swap(buf, NULL, 512U);
        swap(checksum, NULL, 2U);
        ok = (get() & 0x1FU) == 5U; /* accepted */
        ok = stored() && ok;
    }
    swap(&stop, NULL, 1U);
    get();
    ok = stored() && ok;
    ok = command(13U, 0U) == 0U && get() == 0U && ok; /* "did all of it go well?" */
    select(false);
    return ok ? RES_OK : RES_ERROR;
}

uint32_t sd_blocks(void)
{
    uint8_t csd[18]; /* the card's data sheet about itself */
    if (disk_initialize(0U) != 0U)
    {
        return 0U;
    }
    select(true);
    bool ok = command(9U, 0U) == 0U && wait_for(0xFEU);
    swap(NULL, csd, sizeof csd);
    select(false);
    return ok && csd[0] >> 6 == 1U ? (((csd[7] & 0x3FUL) << 16 | (uint32_t)csd[8] << 8 | csd[9]) + 1U) * 1024U : 0U;
}

bool sd_mount(void)
{
    static FATFS fs;
    FRESULT r = f_mount(&fs, "", 1);
    if (r == FR_NO_FILESYSTEM)
    {
        PRINTF("SD card: works, but isn't FAT32 (NTFS or exFAT?): reformat it\r\n");
    }
    return r == FR_OK;
}

bool sd_entry(const char *folder, const char *ending, int n, FILINFO *info)
{
    static DIR dir;
    bool found = false;
    if (f_opendir(&dir, folder) != FR_OK)
    {
        return false;
    }
    while (!found && f_readdir(&dir, info) == FR_OK && info->fname[0])
    {
        const char *end = strrchr(info->fname, '.');
        bool fits       = info->fattrib & AM_DIR ? !ending : ending && end && strcasecmp(end, ending) == 0;
        found           = fits && n-- == 0;
    }
    f_closedir(&dir);
    return found;
}
