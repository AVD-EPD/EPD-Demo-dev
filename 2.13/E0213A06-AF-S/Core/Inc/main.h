/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

void Error_Handler(void);

/* 板级引脚，SPI2 的 SCK 和 SDA 由 HAL_SPI_MspInit 配置。 */
#define EPD_SPI_CS_Pin GPIO_PIN_12
#define EPD_SPI_CS_GPIO_Port GPIOB
#define EPD_Reset_Pin GPIO_PIN_8
#define EPD_Reset_GPIO_Port GPIOA
#define EPD_DC_Pin GPIO_PIN_3
#define EPD_DC_GPIO_Port GPIOB
#define EPD_Busy_Pin GPIO_PIN_4
#define EPD_Busy_GPIO_Port GPIOB

#ifdef __cplusplus
}
#endif
#endif
