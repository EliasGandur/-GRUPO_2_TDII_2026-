/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

// Autores : Gandur Elias - Gandur Juan Ignacio - Gandur Solana.

/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "API_GPIO.h"
#include "API_Delay.h"
#include "API_Debounce.h"
#include "API_LCD_2004A.h"
#include "API_BME280.h"
#include "HC05_Driver.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TIEMPO_MEDICION_MS  500U
#define UMBRAL_RELE_C 27.0f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
led_t LEDS[] = {
    { .port = LED_TEMPERATURA_GPIO_Port, .pin = LED_TEMPERATURA_Pin }, // LED1 (Temperatura)
    { .port = LED_PRESION_GPIO_Port,     .pin = LED_PRESION_Pin     }, // LED2 (Presión)
    { .port = LED_HUMEDAD_GPIO_Port,     .pin = LED_HUMEDAD_Pin     }  // LED3 (Humedad)
};
delay_t pasoDelay1;

debounce_t btnTemperatura;
debounce_t btnHumedad;
debounce_t btnPresion;
debounce_t btnGeneral;

bme280_data_t sensor_data;
HC05_HandleTypeDef bluetooth;
HAL_StatusTypeDef bt_status;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  delayInit(&pasoDelay1, TIEMPO_MEDICION_MS);
  LEDapagado_GPIO(LEDS[0]);
  LEDapagado_GPIO(LEDS[1]);
  LEDapagado_GPIO(LEDS[2]);

  debounceFSM_init(&btnTemperatura, read_temp_pin, onTempPressed, NULL);
  debounceFSM_init(&btnHumedad,     read_hum_pin,     onHumPressed,   NULL);
  debounceFSM_init(&btnPresion,     read_pres_pin,     onPresPressed,  NULL);
  debounceFSM_init(&btnGeneral,     read_general_pin, onGeneralPressed, NULL);

  LCD_Init(&hi2c1);
  LCD_Backlight(true);

  if (!BME280_Init(&hi2c1)) {
      // Error de conexión con el BME280
  }// BME280_Init(&hi2c1);
  bt_status = HC05_Init(&bluetooth, &huart2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  debounceFSM_update(&btnTemperatura);
	  debounceFSM_update(&btnHumedad);
	  debounceFSM_update(&btnPresion);
	  debounceFSM_update(&btnGeneral);

	        // 2. Sincronizamos la lectura del sensor y el refresco del LCD con el delay (500ms)
	        //    De esta forma el bus I2C no se satura y los botones tienen tiempo libre para leerse.
	        if (delayRead(&pasoDelay1)) {

	            // Leemos el sensor y actualizamos el LCD y los datos enviados a la app.

	        	if (BME280_ReadData(&sensor_data))
	        	{
	        	    Relay_CheckAndControl(
	        	        sensor_data.temperature, 27.0f);

	        	    LCD_UpdateStateView(
	        	        sistema_estado, &sensor_data);

	        	    bt_status = HC05_SendSensorData(
	        	        &bluetooth, &sensor_data);
	        	}



	            // Gestionamos el parpadeo de los LEDs según el estado actual
	            switch (sistema_estado) {
	            case 0: //GENERAL
	                   LEDtoggle_GPIO(LEDS[0]);
	                   LEDtoggle_GPIO(LEDS[1]);
	                   LEDtoggle_GPIO(LEDS[2]);
	                   break;

	               case 1: // Temperatura
	                   LEDtoggle_GPIO(LEDS[0]);
	                   LEDapagado_GPIO(LEDS[1]);
	                   LEDapagado_GPIO(LEDS[2]);
	                   break;

	               case 2: // Presion
	                   LEDapagado_GPIO(LEDS[0]);
	                   LEDtoggle_GPIO(LEDS[1]);
	                   LEDapagado_GPIO(LEDS[2]);
	                   break;

	               case 3: // Humedad
	                   LEDapagado_GPIO(LEDS[0]);
	                   LEDapagado_GPIO(LEDS[1]);
	                   LEDtoggle_GPIO(LEDS[2]);
	                   break;

	               default:
	                   sistema_estado = 0;
	                   break;
	            }
	        }


  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_HUMEDAD_GPIO_Port, LED_HUMEDAD_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_TEMPERATURA_GPIO_Port, LED_TEMPERATURA_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(REL__GPIO_Port, REL__Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_PRESION_GPIO_Port, LED_PRESION_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : button_Pin */
  GPIO_InitStruct.Pin = button_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(button_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_HUMEDAD_Pin */
  GPIO_InitStruct.Pin = LED_HUMEDAD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_HUMEDAD_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_TEMPERATURA_Pin */
  GPIO_InitStruct.Pin = LED_TEMPERATURA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_TEMPERATURA_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BOTON_TEMPERATURA_Pin BOTON_HUMEDAD_Pin */
  GPIO_InitStruct.Pin = BOTON_TEMPERATURA_Pin|BOTON_HUMEDAD_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : REL__Pin */
  GPIO_InitStruct.Pin = REL__Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(REL__GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BOTON_GENERAL_Pin */
  GPIO_InitStruct.Pin = BOTON_GENERAL_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BOTON_GENERAL_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BOTON_PRESION_Pin */
  GPIO_InitStruct.Pin = BOTON_PRESION_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BOTON_PRESION_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LED_PRESION_Pin */
  GPIO_InitStruct.Pin = LED_PRESION_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PRESION_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
//No se utiliza pero las dejamos por si se desea ampliar la aplicación//
void HAL_UART_RxCpltCallback(
    UART_HandleTypeDef *huart
)
{
    HC05_RxCallback(&bluetooth, huart);
}

void HAL_UART_ErrorCallback(
    UART_HandleTypeDef *huart
)
{
    HC05_ErrorCallback(&bluetooth, huart);
}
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

#ifdef  USE_FULL_ASSERT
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
