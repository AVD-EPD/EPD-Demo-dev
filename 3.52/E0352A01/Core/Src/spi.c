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
  /* Stay in 1-line mode. Reads and writes only flip BIDIOE, not BIDIMODE. */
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

/* SPI2 uses PB15 for both transmit and receive in single-wire half-duplex mode. */
/* With APB1 at 36 MHz, transmit at 9 MHz and receive at 1.125 MHz. */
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

/* Assert chip select separately for each byte to preserve board timing. Release it before handling a transfer error. */
static void WriteByte(uint8_t value)
{
    HAL_StatusTypeDef status;
    EPD_CS_L;
    status = HAL_SPI_Transmit(&hspi2, &value, 1, 1000);
    EPD_CS_H;
    if (status != HAL_OK) Error_Handler();
}

/* Drive DC low for commands and high for parameters or image data. */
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

/* Hold CS low for the whole payload. UC8253 image writes must not pulse CS per byte. */
void SPI2_Write_Buffer(const uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;

    if (data == NULL || len == 0U)
        return;

    SPI2_SetWriteSpeed();
    EPD_DC_H;
    EPD_CS_L;
    status = HAL_SPI_Transmit(&hspi2, (uint8_t *)data, len, 1000);
    EPD_CS_H;
    if (status != HAL_OK) Error_Handler();
}

void SPI2_Write_Repeat(uint8_t value, uint16_t len)
{
    uint8_t chunk[64];
    uint16_t n;
    uint16_t i;
    HAL_StatusTypeDef status;

    if (len == 0U)
        return;

    for (i = 0; i < (uint16_t)sizeof(chunk); ++i)
        chunk[i] = value;

    SPI2_SetWriteSpeed();
    EPD_DC_H;
    EPD_CS_L;
    while (len > 0U)
    {
        n = (len > (uint16_t)sizeof(chunk)) ? (uint16_t)sizeof(chunk) : len;
        status = HAL_SPI_Transmit(&hspi2, chunk, n, 1000);
        if (status != HAL_OK)
        {
            EPD_CS_H;
            Error_Handler();
            return;
        }
        len -= n;
    }
    EPD_CS_H;
}

/**
 * @brief Keep chip select asserted while sending the command and switching to single-wire reception. Restore transmit mode after reading.
 * @param cmd Read command, e.g. 0x70 for version or 0x40 for temperature.
 * @param[out] frame Receive buffer with space for at least length bytes.
 * @param length Total bytes to receive, including any required dummy bytes.
 * @param wait_busy Pass 0 for version reads or 1 for temperature reads to wait up to one second for BUSY to clear.
 * @return HAL_OK on success, HAL_ERROR for invalid arguments, HAL_TIMEOUT if the wait expires,
 *         or the corresponding HAL status on SPI transfer failure.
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
    /* 1-line receive: clear BIDIOE so SDA can be driven by the panel. Do not switch to 2-line. */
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
    /* Receive the entire frame in one transfer. Keep the leading REV dummy byte for the caller to skip. */
    if (status == HAL_OK)
        status = HAL_SPI_Receive(&hspi2, frame, length, 1000);
    /* Release chip select and restore write settings even after a timeout or transfer failure. */
    __HAL_SPI_DISABLE(&hspi2);
    EPD_CS_H;
    SPI2_SetWriteSpeed();
    /* 1-line transmit: set BIDIOE. Direction stays SPI_DIRECTION_1LINE. */
    SPI_1LINE_TX(&hspi2);
    return status;
}
