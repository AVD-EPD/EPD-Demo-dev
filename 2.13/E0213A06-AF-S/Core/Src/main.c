/* E0213A06-AF-S: clear (GC), APPLE (DU), WHALE (DU), AVD (GC), sleep. */
#include "main.h"
#include <stdio.h>

/* Board peripherals */
#include "gpio.h"
#include "spi.h"
#include "usart.h"

/* Display driver and image assets */
#include "E0213A06.h"
#include "pic.h"

#define EPD_FRAME_INTERVAL_MS 1500U

void SystemClock_Config(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_SPI2_Init();

    printf("E0213A06 display demo\r\n");
    EPD_Init();

    /* EPD_DisplayImage(new image, previous image). */
    printf("Frame 1\r\n");
    EPD_SelectWaveform(EPD_FULL);
    EPD_DisplayImage(ALL_W, ALL_W);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 2\r\n");
    EPD_SelectWaveform(EPD_PARTIAL);
    EPD_DisplayImage(APPLE, ALL_W);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 3\r\n");
    EPD_SelectWaveform(EPD_PARTIAL);
    EPD_DisplayImage(WHALE, APPLE);
    HAL_Delay(EPD_FRAME_INTERVAL_MS);

    printf("Frame 4\r\n");
    EPD_SelectWaveform(EPD_FULL);
    EPD_DisplayImage(AVD, WHALE);

    EPD_Sleep();

    /* Leave the panel asleep with the last frame visible. Skip further clears and refreshes. */
    for (;;) { __WFI(); }
}

/* Multiply the 12 MHz external crystal frequency by six. APB1 supplies SPI2 with a 36 MHz clock. */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
