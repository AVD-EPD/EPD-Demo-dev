/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   This file contains all the function prototypes for
  *          the gpio.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */
#define EPD_CS_H HAL_GPIO_WritePin(EPD_SPI_CS_GPIO_Port,EPD_SPI_CS_Pin,GPIO_PIN_SET)
#define EPD_CS_L HAL_GPIO_WritePin(EPD_SPI_CS_GPIO_Port,EPD_SPI_CS_Pin,GPIO_PIN_RESET)

#define EPD_DC_H HAL_GPIO_WritePin(EPD_DC_GPIO_Port,EPD_DC_Pin,GPIO_PIN_SET)
#define EPD_DC_L HAL_GPIO_WritePin(EPD_DC_GPIO_Port,EPD_DC_Pin,GPIO_PIN_RESET)

#define EPD_BUSY_STATUS HAL_GPIO_ReadPin(EPD_Busy_GPIO_Port,EPD_Busy_Pin)

#define EPD_Reset_H HAL_GPIO_WritePin(EPD_Reset_GPIO_Port,EPD_Reset_Pin,GPIO_PIN_SET)
#define EPD_Reset_L HAL_GPIO_WritePin(EPD_Reset_GPIO_Port,EPD_Reset_Pin,GPIO_PIN_RESET)
/* USER CODE END Private defines */

void MX_GPIO_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

