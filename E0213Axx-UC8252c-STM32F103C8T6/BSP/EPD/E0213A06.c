/* E0213A06 黑白显示驱动。屏幕命令集中在本文件，SPI 方向和速率由 spi.c 管理。 */
#include "E0213A06.h"
#include "gpio.h"
#include "spi.h"
#include <stdio.h>

/* 这版 OTP 的 TR0~TR5 为 GC，TR6~TR11 为 DU。50 仍属于 GC。 */
#define GC_MAX_VALUE 50U
#define DU_OFFSET    50U
#define BUSY_TIMEOUT_MS    30000U

/* RST 低电平复位。释放后由调用方等待 BUSY 变高，再访问屏幕。 */
static void EPD_Reset(void)
{
    HAL_Delay(10);
    EPD_Reset_H;
    HAL_Delay(10);
    EPD_Reset_L;
    HAL_Delay(10);
    EPD_Reset_H;
}

/* BUSY 低电平表示忙。超时后停止，不在状态未知时继续写入下一帧。 */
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

/* 读取 REV，核对本示例要求的标识 0x42、0x57。 */
static void EPD_CheckRevision(void)
{
    /* 0x70 返回一个空字节和五个数据字节。标识在有效数据的下标 1、2。 */
    uint8_t frame[1 + 5];
    const uint8_t *rev = frame + 1;
    if (EPD_SPI_ReadFrame(0x70, frame, sizeof(frame), 0) != HAL_OK)
    {
        printf("REV read failed\r\n");
        Error_Handler();
        return;
    }
    printf("REV: %02X %02X %02X\r\n", rev[1], rev[2], rev[3]);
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
}

int8_t EPD_ReadTemperature(void)
{
    uint8_t raw = 0;
    EPD_WaitBusy();
    SPI2_Write_Cmd(0x41);
    SPI2_Write_Data(0x00); /* 选择内部温度传感器。 */
    EPD_WaitBusy();
    /* 0x40 读温度。最后一个参数为 1，表示发出命令后先等 BUSY 释放。 */
    if (EPD_SPI_ReadFrame(0x40, &raw, 1, 1) != HAL_OK)
    {
        printf("Temperature read failed\r\n");
        Error_Handler();
    }
    return (int8_t)raw;
}

/* 查表值与传感器读数分开，串口始终显示原始有符号温度。 */
static uint8_t EPD_GetWaveformValue(EPD_RefreshMode mode, int8_t temperature)
{
    int t = temperature;
    if (t < 0) t = 0;
    if (t > (int)GC_MAX_VALUE) t = GC_MAX_VALUE;

    if (mode == EPD_FULL)
        return (uint8_t)t;

    /* 0 度加 50 仍命中 GC。DU 从 51 起，最高 100 命中 TR11。 */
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

    /* 每帧先复位再测温，避免沿用上一帧的 E5 设定。 */
    EPD_Reset();
    EPD_WaitBusy();
    temperature = EPD_ReadTemperature();
    wave = EPD_GetWaveformValue(mode, temperature);

    /* 本屏 OTP 的配置顺序：先写 0xE0 = 0x02，再通过 0xE5 指定查表值。
       例如实测 19 摄氏度时，GC 写 19，DU 写 69。偏移量只用于选波形。 */
    SPI2_Write_Cmd(0xE0);
    SPI2_Write_Data(0x02);

    SPI2_Write_Cmd(0xE5);
    SPI2_Write_Data(wave);

    printf("Temperature=%d C, mode=%s, E5=%u (0x%02X)\r\n",
           (int)temperature, mode == EPD_FULL ? "GC" : "DU",
           (unsigned)wave, (unsigned)wave);
    SPI2_Write_Cmd(0x04); /* 开启驱动电源，等待就绪后再写图。 */
    EPD_WaitBusy();
}

/* 两种刷新模式都写满 250 行，每行 16 字节，包含行尾的补齐位。 */
static void EPD_WriteImage(uint8_t command, const uint8_t *image)
{
    uint32_t i;
    SPI2_Write_Cmd(command);
    for (i = 0; i < EPD_FRAME_BYTES; ++i)
    {
        /* 工程图片与控制器需要的黑白极性相反。 */
        SPI2_Write_Data((uint8_t)~image[i]);
    }
}

static void EPD_Update(void)
{
    SPI2_Write_Cmd(0x04); /* POWER ON：写图后再次上电。 */
    EPD_WaitBusy();

    SPI2_Write_Cmd(0x12); /* DISPLAY REFRESH：触发刷新。 */
    EPD_WaitBusy();

    SPI2_Write_Cmd(0x02); /* POWER OFF：关闭驱动电源。 */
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

    /* 接口参数按新图、旧图排列，发送时先写旧图 0x10，再写新图 0x13。 */
    EPD_WriteImage(0x10, old_dat);
    EPD_WriteImage(0x13, new_dat);
    EPD_Update();
}

void EPD_Sleep(void)
{
    /* DEEP SLEEP：进入深度睡眠。再次显示前调用 EPD_Init()。 */
    SPI2_Write_Cmd(0x07);
    SPI2_Write_Data(0xA5);
}
