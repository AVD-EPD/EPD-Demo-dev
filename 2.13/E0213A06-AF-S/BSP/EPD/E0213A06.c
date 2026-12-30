/* E0213A06 monochrome display driver. This file handles panel commands. spi.c controls SPI direction and speed. */
#include "E0213A06.h"
#include "gpio.h"
#include "spi.h"
#include <stdio.h>

/* This OTP revision uses GC for TR0-TR5 and DU for TR6-TR11. A lookup value of 50 still selects GC. */
#define GC_MAX_VALUE 50U
#define DU_OFFSET    50U
#define BUSY_TIMEOUT_MS    30000U

/* RST is active low. After releasing it, the caller must wait for BUSY to go high before accessing the panel. */
static void EPD_Reset(void)
{
    HAL_Delay(10);
    EPD_Reset_H;
    HAL_Delay(10);
    EPD_Reset_L;
    HAL_Delay(10);
    EPD_Reset_H;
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
    /* 0x70 returns one dummy byte followed by five data bytes. Data bytes 1 and 2 (zero-based) hold the ID. */
    uint8_t frame[1 + 5];
    const uint8_t *rev = frame + 1;
    if (EPD_SPI_ReadFrame(0x70, frame, sizeof(frame), 0) != HAL_OK)
    {
        printf("Panel check failed\r\n");
        Error_Handler();
        return;
    }
    if (rev[1] != 0x42 || rev[2] != 0x57)
    {
        printf("Unexpected panel revision\r\n");
        Error_Handler();
    }
}

void EPD_Init(void)
{
    EPD_Reset();
    EPD_WaitBusy();
    EPD_CheckRevision();
    printf("Panel check passed\r\n");
}

int8_t EPD_ReadTemperature(void)
{
    uint8_t raw = 0;
    EPD_WaitBusy();
    SPI2_Write_Cmd(0x41);
    SPI2_Write_Data(0x00); /* Select the internal temperature sensor. */
    EPD_WaitBusy();
    /* 0x40 reads the temperature. Set the last argument to 1 to wait for BUSY to clear after sending the command. */
    if (EPD_SPI_ReadFrame(0x40, &raw, 1, 1) != HAL_OK)
    {
        printf("Temperature read failed\r\n");
        Error_Handler();
    }
    return (int8_t)raw;
}

/* Keep the lookup value separate so the serial log always shows the raw signed temperature. */
static uint8_t EPD_GetWaveformValue(EPD_RefreshMode mode, int8_t temperature)
{
    int t = temperature;
    if (t < 0) t = 0;
    if (t > (int)GC_MAX_VALUE) t = GC_MAX_VALUE;

    if (mode == EPD_FULL)
        return (uint8_t)t;

    /* Adding 50 at 0 C still selects GC. DU starts at 51 and the maximum value of 100 selects TR11. */
    if (t == 0) t = 1;
    return (uint8_t)(t + DU_OFFSET);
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

    /* Reset before measuring temperature for each frame to clear the previous waveform settings. */
    EPD_Reset();
    EPD_WaitBusy();
    temperature = EPD_ReadTemperature();
    wave = EPD_GetWaveformValue(mode, temperature);

    /* Select the waveform based on temperature and refresh mode. */
    SPI2_Write_Cmd(0xE0);
    SPI2_Write_Data(0x02);

    SPI2_Write_Cmd(0xE5);
    SPI2_Write_Data(wave);

    printf("Temperature=%d C, mode=%s\r\n", (int)temperature, mode == EPD_FULL ? "GC" : "DU");
    SPI2_Write_Cmd(0x04); /* Power on the driver and wait until it is ready before writing the image. */
    EPD_WaitBusy();
}

/* Both modes write all 250 rows of 16 bytes each, including padding bits. */
static void EPD_WriteImage(uint8_t command, const uint8_t *image)
{
    uint32_t i;
    SPI2_Write_Cmd(command);
    for (i = 0; i < EPD_FRAME_BYTES; ++i)
    {
        SPI2_Write_Data(image[i]);
    }
}

static void EPD_Update(void)
{
    SPI2_Write_Cmd(0x04); /* Power on the driver again after writing the image. */
    EPD_WaitBusy();

    SPI2_Write_Cmd(0x12); /* Trigger a display refresh. */
    EPD_WaitBusy();

    SPI2_Write_Cmd(0x02); /* Power off the driver. */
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
