/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.c
  * @brief   This file provides code for the configuration
  *          of the SPI instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
	
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "spi.h"
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

SPI_HandleTypeDef hspi2;

/* SPI2 init function */
void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_1LINE;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI2)
  {
  /* USER CODE BEGIN SPI2_MspInit 0 */

  /* USER CODE END SPI2_MspInit 0 */
    /* SPI2 clock enable */
    __HAL_RCC_SPI2_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**SPI2 GPIO Configuration
    PB13     ------> SPI2_SCK
    PB15     ------> SPI2_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI2_MspInit 1 */

  /* USER CODE END SPI2_MspInit 1 */
  }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{

  if(spiHandle->Instance==SPI2)
  {
  /* USER CODE BEGIN SPI2_MspDeInit 0 */

  /* USER CODE END SPI2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI2_CLK_DISABLE();

    /**SPI2 GPIO Configuration
    PB13     ------> SPI2_SCK
    PB15     ------> SPI2_MOSI
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_13|GPIO_PIN_15);

  /* USER CODE BEGIN SPI2_MspDeInit 1 */

  /* USER CODE END SPI2_MspDeInit 1 */
  }
}

/* SPI2 单线半双工通信，PB15 同时用于发送和接收。 */
/* APB1 为 36 MHz。发送用 9 MHz，单线接收用 1.125 MHz。 */
#define SPI2_WRITE_PRESCALER  SPI_BAUDRATEPRESCALER_4
#define SPI2_READ_PRESCALER   SPI_BAUDRATEPRESCALER_32

static void SPI2_SetBaudrate(uint32_t prescaler)
{
	__HAL_SPI_DISABLE(&hspi2);
	hspi2.Init.BaudRatePrescaler = prescaler;
	MODIFY_REG(hspi2.Instance->CR1, SPI_CR1_BR, prescaler);
	/* HAL starts SCK only when the next transfer is ready. */
}

static void SPI2_SetWriteSpeed(void)
{
	SPI2_SetBaudrate(SPI2_WRITE_PRESCALER);
}

static void SPI2_SetReadSpeed(void)
{
	SPI2_SetBaudrate(SPI2_READ_PRESCALER);
}

/* 每字节独立片选，保持原板时序。传输失败时先释放片选。 */
static void WriteByte(uint8_t value)
{
    HAL_StatusTypeDef status;
    EPD_CS_L;
    status = HAL_SPI_Transmit(&hspi2, &value, 1, 1000);
    EPD_CS_H;
    if (status != HAL_OK) Error_Handler();
}

/* DC 低电平表示命令，高电平表示参数或图像数据。 */
void SPI2_Write_Cmd(uint8_t value)
{
    EPD_DC_L;
    WriteByte(value);
}

void SPI2_Write_Data(uint8_t value)
{
    EPD_DC_H;
    WriteByte(value);
}

/**
 * @brief 在一次片选内发送命令并切换到单线接收，读完后恢复发送方向。
 * @param cmd 读取命令，如 0x70 读取版本，0x40 读取温度。
 * @param[out] frame 接收缓冲区，至少可容纳 length 字节。
 * @param length 总接收字节数，包含协议规定的空字节。
 * @param wait_busy 读版本传 0，读温度传 1，后者最多等待 BUSY 释放 1 秒。
 * @return 成功返回 HAL_OK，参数无效返回 HAL_ERROR，等待超时返回 HAL_TIMEOUT，
 *         SPI 传输失败时返回相应的 HAL 状态。
 */
HAL_StatusTypeDef EPD_SPI_ReadFrame(uint8_t cmd, uint8_t *frame, uint16_t length,
                                    uint8_t wait_busy)
{
    HAL_StatusTypeDef status;
    uint32_t start;

    if (!frame || !length) return HAL_ERROR;
    SPI2_SetWriteSpeed();
    EPD_DC_L;
    EPD_CS_L;
    status = HAL_SPI_Transmit(&hspi2, &cmd, 1, 1000);
    EPD_DC_H;
    SPI2_SetReadSpeed();
    /* 释放共用的 SDA 线，让屏幕驱动数据。 */
    SPI_1LINE_RX(&hspi2);
    if (status == HAL_OK && wait_busy)
    {
        start = HAL_GetTick();
        while (EPD_BUSY_STATUS == GPIO_PIN_RESET)
        {
            if ((HAL_GetTick() - start) >= 1000U)
            {
                status = HAL_TIMEOUT;
                break;
            }
        }
    }
    /* 连续接收整帧。读 REV 时保留首个空字节，由上层跳过。 */
    if (status == HAL_OK)
        status = HAL_SPI_Receive(&hspi2, frame, length, 1000);
    /* 即使超时或传输失败，也要释放片选并恢复写入配置。 */
    __HAL_SPI_DISABLE(&hspi2);
    EPD_CS_H;
    SPI2_SetWriteSpeed();
    SPI_1LINE_TX(&hspi2);
    return status;
}
