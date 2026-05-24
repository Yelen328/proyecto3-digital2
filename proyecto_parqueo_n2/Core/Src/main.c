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
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include <string.h>
#include "neopixel.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;
DMA_HandleTypeDef hdma_tim1_ch1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
const uint8_t tabla7seg[10] =
{
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111  // 9
};

char uart_buf[100];
uint8_t aTxBuffer[4];
uint8_t aRxBuffer[4];
float brillo_led;
uint16_t adc_buffer[4];

// --- VARIABLE PARA CONSOLIDAR LOS ESTADOS DE LOS CANALES (CH6, CH7, CH8, CH9) ---
uint8_t estado_canales_i2c = 0;
// ====================================================================
uint32_t tiempo_bajo_20[4] = {0, 0, 0, 0};  // Guarda el tiempo en ms para cada canal
uint8_t bajo_20_activo[4]  = {0, 0, 0, 0};  // Banderas de estado para la temporización
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM1_Init(void);
static void MX_ADC1_Init(void);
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
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_USART2_UART_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  GPIOC->BSRR = (0xFF << 16);          // Apagar PC0–PC7
  GPIOC->BSRR = (tabla7seg[2] & 0xFF); // Encender número 2 (Esclavo 2)

  if(HAL_I2C_EnableListen_IT(&hi2c1) != HAL_OK){
 	  Error_Handler();
   }

  pixelClear();
  setBrightness(40);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  HAL_ADC_Start(&hadc1);
	  	  		if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
	  	  			adc_buffer[0] = HAL_ADC_GetValue(&hadc1); // CH9
	  	  		}
	  	  		HAL_ADC_Start(&hadc1);
	  	  		if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
	  	  			adc_buffer[1] = HAL_ADC_GetValue(&hadc1); // CH10
	  	  		}
	  	  		HAL_ADC_Start(&hadc1);
	  	  		if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
	  	  			adc_buffer[2] = HAL_ADC_GetValue(&hadc1); // CH12
	  	  		}
	  	  		HAL_ADC_Start(&hadc1);
	  	  		if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
	  	  			adc_buffer[3] = HAL_ADC_GetValue(&hadc1); // CH13
	  	  		}
	  	  		HAL_ADC_Stop(&hadc1);

	  	  		// Flag para refrescar los neopixels solo si hubo cambios
	  	  		uint8_t actualizar_leds = 0;
	  	  		uint32_t tick_actual = HAL_GetTick();

	  	  		// --- PROCESAMIENTO NO BLOQUEANTE DE CANALES ---
	  	  		for (int i = 0; i < 4; i++) {
	  	  			int base_led = i * 4; // Determina el bloque de 4 LEDs para este canal

	  	  			// CASO 1: Mayor a 2500 -> Encender 3ro y 4to en Rojo inmediatamente
	  	  			if (adc_buffer[i] < 1600) {
	  	  				// Resetear el conteo de los 3 segundos de este canal
	  	  				bajo_20_activo[i] = 0;
	  	  				// Apagar bandera I2C de este canal
	  	  				estado_canales_i2c &= ~(1 << i);

	  	  				// Configurar LEDs (1ro y 2do Apagados, 3ro y 4to Rojos)
	  	  				setPixelColor(base_led + 0, 0, 0, 0);
	  	  				setPixelColor(base_led + 1, 0, 0, 0);
	  	  				setPixelColor(base_led + 2, 255, 0, 0); // Rojo
	  	  				setPixelColor(base_led + 3, 255, 0, 0); // Rojo
	  	  				actualizar_leds = 1;
	  	  			}
	  	  			// CASO 2: Menor a 20 -> Iniciar o verificar temporizador de 3 segundos
	  	  			else if (adc_buffer[i] > 1600) {
	  	  				if (!bajo_20_activo[i]) {
	  	  					// Si es la primera vez que cae por debajo de 20, empezamos a contar
	  	  					bajo_20_activo[i] = 1;
	  	  					tiempo_bajo_20[i] = tick_actual;
	  	  				}
	  	  				else {
	  	  					// Si ya estaba bajo 20, evaluamos si ya pasaron los 3000 ms (3 segundos)
	  	  					if ((tick_actual - tiempo_bajo_20[i]) >= 3000) {
	  	  						// Activar bandera I2C para este canal
	  	  						estado_canales_i2c |= (1 << i);

	  	  						// Configurar LEDs (1ro y 2do en Verde, 3ro y 4to Apagados)
	  	  						setPixelColor(base_led + 0, 0, 255, 0); // Verde
	  	  						setPixelColor(base_led + 1, 0, 255, 0); // Verde
	  	  						setPixelColor(base_led + 2, 0, 0, 0);
	  	  						setPixelColor(base_led + 3, 0, 0, 0);
	  	  						actualizar_leds = 1;
	  	  					}
	  	  				}
	  	  			}
	  	  			// CASO 3: Estado intermedio (entre 20 y 50)
	  	  			else {
	  	  				// Si el valor vuelve a la normalidad, destruimos el conteo de tiempo y banderas
	  	  				bajo_20_activo[i] = 0;
	  	  				estado_canales_i2c &= ~(1 << i);
	  	  			}
	  	  		}

	  	  		// Si hubo un cambio en los estados, actualizamos LEDs y la Pantalla LCD
	  	  			if (actualizar_leds) {
	  	  				pixelShow(); // Actualiza las tiras LED

	  	  				// --- ACTUALIZACIÓN DE LA PANTALLA LCD ---

	  	  			}


	  	  		// --- Transmitir telemetría por UART ---
	  	  		int len = sprintf(uart_buf, "CH9:%d CH10:%d CH12:%d CH13:%d | I2C_Flags: 0x%02X\r\n",
	  	  						  adc_buffer[0], adc_buffer[1], adc_buffer[2], adc_buffer[3], estado_canales_i2c);
	  	  		HAL_UART_Transmit(&huart2, (uint8_t*)uart_buf, len, 100);

	  	  		// Retraso del ciclo principal (200ms es seguro y no afecta al I2C que corre por interrupciones)
	  	  		HAL_Delay(200);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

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

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_7;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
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
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 80; // Dirección decimal 80 = 0x50. ¡Asegúrate de que coincida con tu dirección en Arduino!
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 105-1;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_TIM_MspPostInit(&htim1);
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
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
}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{
  __HAL_RCC_DMA2_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA2_Stream1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream1_IRQn);
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOC, led0_7s_Pin|led1_7s_Pin|led2_7s_Pin|led3_7s_Pin
                          |led4_7s_Pin|led5_7s_Pin|led6_7s_Pin, GPIO_PIN_RESET);

  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = led0_7s_Pin|led1_7s_Pin|led2_7s_Pin|led3_7s_Pin
                          |led4_7s_Pin|led5_7s_Pin|led6_7s_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *hi2c){
	HAL_I2C_EnableListen_IT(hi2c);
}

void HAL_I2C_AddrCallback(I2C_HandleTypeDef *hi2c, uint8_t TransferDirection, uint16_t AddrMatchCode){
	if (TransferDirection == I2C_DIRECTION_TRANSMIT) {
		if (HAL_I2C_Slave_Seq_Receive_IT(&hi2c1, (uint8_t*) aRxBuffer, 1, I2C_FIRST_AND_LAST_FRAME) != HAL_OK) {
			Error_Handler();
		}
	}
	else if (TransferDirection == I2C_DIRECTION_RECEIVE) {
		// ====================================================================
		// --- ACTUALIZACIÓN DE ARREGLO DE TRANSMISIÓN EXACTAMENTE IGUAL ---
		// ====================================================================
		// Desglosamos la máscara de bits en bytes individuales (0 o 1) para las 4 posiciones
		aTxBuffer[0] = (estado_canales_i2c & (1 << 0)) ? 1 : 0; // Estado CH6
		aTxBuffer[1] = (estado_canales_i2c & (1 << 1)) ? 1 : 0; // Estado CH7
		aTxBuffer[2] = (estado_canales_i2c & (1 << 2)) ? 1 : 0; // Estado CH8
		aTxBuffer[3] = (estado_canales_i2c & (1 << 3)) ? 1 : 0; // Estado CH9

		if (HAL_I2C_Slave_Seq_Transmit_IT(&hi2c1, (uint8_t*) aTxBuffer, 4, I2C_FIRST_AND_LAST_FRAME) != HAL_OK) {
			Error_Handler();
		}
	}
}

void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *I2cHandle) {
    if (aRxBuffer[0] == 65) {
    	HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    }
    aRxBuffer[0] = 0x00;
    HAL_I2C_EnableListen_IT(I2cHandle);
}

void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *I2cHandle){
    // Reiniciar la escucha IT inmediatamente después de terminar una transmisión exitosa
    HAL_I2C_EnableListen_IT(I2cHandle);
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *I2cHandle) {
    if (HAL_I2C_GetError(I2cHandle) != HAL_I2C_ERROR_AF) {
        Error_Handler();
    }
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
