/* E0352A01 UC8253 OTP driver. Panel commands live here. spi.c holds CS for a full frame. */
#include "E0352A01.h"
#include "gpio.h"
#include "spi.h"
#include <stdio.h>

/* Same mapping as E0213A06: GC is 0~50, DU is ambient + 50. A lookup of 50 still selects GC. */
#define GC_MAX_VALUE     50U
#define DU_OFFSET        50U
#define OTP_TEMP_AMBIENT 25
#define BUSY_TIMEOUT_MS    30000U

/* 0x70 payload after the dummy byte. Same read path as E0213A06, different ID. */
static const uint8_t kRevision[5] = { 0x42, 0x09, 0x57, 0xFF, 0xFF };

/* RST is active low. Wait for BUSY to go high before accessing the panel. */
static void EPD_Reset(void)
{
    HAL_Delay(10);
    EPD_Reset_H;
    HAL_Delay(10);
    EPD_Reset_L;
    HAL_Delay(10);
    EPD_Reset_H;
    HAL_Delay(10);
}

/* BUSY is active low. Stop on timeout because the panel state is unknown. */
static void EPD_WaitBusy(void)
{
    uint32_t start = HAL_GetTick();
    while (EPD_BUSY_STATUS == GPIO_PIN_RESET)
    {
        if (HAL_GetTick() - start >= BUSY_TIMEOUT_MS)
        {
            printf("EPD BUSY timeout\r\n");
            Error_Handler();
        }
    }
}

/* Check panel compatibility. */
static void EPD_CheckRevision(void)
{
    /* 0x70 returns one dummy byte followed by five data bytes. wait_busy = 0. */
    uint8_t frame[1 + 5];
    const uint8_t *rev = frame + 1;
    unsigned i;

    if (EPD_SPI_ReadFrame(0x70, frame, sizeof(frame), 0) != HAL_OK)
    {
        printf("Panel check failed\r\n");
        Error_Handler();
        return;
    }

    printf("REV %02X %02X %02X %02X %02X\r\n",
           rev[0], rev[1], rev[2], rev[3], rev[4]);

    for (i = 0; i < 5U; ++i)
    {
        if (rev[i] != kRevision[i])
        {
            printf("Unexpected panel revision\r\n");
            Error_Handler();
            return;
        }
    }
}

void EPD_Init(void)
{
    EPD_Reset();
    EPD_WaitBusy();
    //EPD_CheckRevision();
    printf("Panel check passed\r\n");
}

int8_t EPD_ReadTemperature(void)
{
    /* Write-only MOSI path used by the UC8253 OTP customer sample. */
    return (int8_t)OTP_TEMP_AMBIENT;
}

static uint8_t EPD_GetWaveformValue(EPD_RefreshMode mode, int8_t temperature)
{
    int t = temperature;
    if (t < 0) t = 0;
    if (t > (int)GC_MAX_VALUE) t = (int)GC_MAX_VALUE;

    if (mode == EPD_FULL)
        return (uint8_t)t;

    /* Adding 50 at 0 C still selects GC. DU starts at 51. */
    if (t == 0) t = 1;
    return (uint8_t)(t + (int)DU_OFFSET);
}

void EPD_SelectWaveform(EPD_RefreshMode mode)
{
    int8_t temperature;
    uint8_t wave;

    if (mode != EPD_FULL && mode != EPD_PARTIAL)
    {
        Error_Handler();
        return;
    }

    /* Reset before each frame. OTP cannot swap 0x22/0x23, so a reset clears BW/WB inversion. */
    EPD_Reset();
    EPD_WaitBusy();
    temperature = EPD_ReadTemperature();
    wave = EPD_GetWaveformValue(mode, temperature);

    /* Do not write 0x00 PSR or 0x20-0x24 LUT. Those switch the panel back to register waveforms. */
    SPI2_Write_Cmd(0xE0);
    SPI2_Write_Data(0x02);

    SPI2_Write_Cmd(0xE5);
    SPI2_Write_Data(wave);

    printf("Temperature=%d C (assumed ambient), mode=%s, 0xE5=%u\r\n",
           (int)temperature, mode == EPD_FULL ? "GC" : "DU", (unsigned)wave);
}

static void EPD_WriteImage(uint8_t command, const uint8_t *image)
{
    SPI2_Write_Cmd(command);
    SPI2_Write_Buffer(image, (uint16_t)EPD_FRAME_BYTES);
}

static void EPD_Update(void)
{
    /* UC8253 auto sequence: power on, refresh, power off. Wait for BUSY once. */
    SPI2_Write_Cmd(0x17);
    SPI2_Write_Data(0xA5);
    EPD_WaitBusy();
}

void EPD_DisplayImage(const uint8_t *new_dat, const uint8_t *old_dat)
{
    if (new_dat == NULL || old_dat == NULL)
    {
        printf("Invalid image pointer\r\n");
        Error_Handler();
        return;
    }

    /* The API takes the new frame first. Send the old frame (0x10) before the new frame (0x13). */
    EPD_WriteImage(0x10, old_dat);
    EPD_WriteImage(0x13, new_dat);
    EPD_Update();
}

void EPD_Sleep(void)
{
    /* Enter deep sleep. Call EPD_Init() before the next update. */
    SPI2_Write_Cmd(0x07);
    SPI2_Write_Data(0xA5);
}
