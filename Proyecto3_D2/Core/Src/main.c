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
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ili9341.h"
#include "Bitmaps.h"
#include "stdio.h"
#include <string.h>
#include "neopixel.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

FATFS fs;
FATFS *pfs;
FIL  fil;
FRESULT fres;
DWORD fre_clust;
uint32_t totalSpace, freeSpace;
char buffer[100];
char uart_buf[100];     // Buffer para el texto de la UART
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim8;
DMA_HandleTypeDef hdma_tim8_ch1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile unsigned int Timer1 = 0;
volatile unsigned int Timer2 = 0;
float brillo_led;
extern uint16_t fondoSpace[];
extern uint16_t carrito[];
uint8_t aTxBuffer[10];
uint8_t aRxBuffer[10];
uint16_t adc_buffer[4];

uint32_t tiempo_bajo_20[4] = {0, 0, 0, 0};  // Guarda el "Timestamp" de cada canal
uint8_t bajo_20_activo[4] = {0, 0, 0, 0};   // Flag para saber si el conteo de 3s inició
uint8_t estado_canales_i2c = 0x00;           // Registro de banderas para enviar por I2C
                                             // Bit 0 = CH9, Bit 1 = CH10, Bit 2 = CH12, Bit 3 = CH13
uint8_t estado_pantalla_previo[4] = {0xFF, 0xFF, 0xFF, 0xFF};
// Definimos las coordenadas (X, Y) en la pantalla para cada uno de los 4 canales
// Ajusta estos números a donde quieras que aparezcan en tu pantalla de 320x240
const uint16_t carrito_X[4] = { 30,  90, 160, 230 }; // Posición X para CH9, CH10, CH12, CH13
const uint16_t carrito_Y[4] = { 150, 150, 150, 150 }; // Posición Y (aquí están todos alineados en la misma fila)

#define CARRO_ANCHO 26
#define CARRO_ALTO  42
#define COLOR_GRIS  0xB514 // Color gris en formato RGB565 (puedes cambiarlo al gris de tu fondo)
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM8_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void transmit_uart(char *string) {
	uint8_t len = strlen(string);
	HAL_UART_Transmit(&huart2, (uint8_t*) string, len, 200);
}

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
  MX_FATFS_Init();
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  MX_TIM8_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
//  pixelClear();
//     setPixelColor(0,255,0,0);//Rojo
//     setPixelColor(1,0,255,0);//Verde
//     setPixelColor(2,255,0,0);//Rojo
//     setPixelColor(3,0,255,0);//Verde
//     setPixelColor(4,255,0,0);//Rojo
//     setPixelColor(5,0,255,0);//Verde
//     setPixelColor(6,255,0,0);//Rojo
//     setPixelColor(7,0,255,0);//Verde
//     setPixelColor(8,255,0,0);//Rojo
// 	setPixelColor(9,0,255,0);//Verde
// 	setPixelColor(10,255,0,0);//Rojo
// 	setPixelColor(11,0,255,0);//Verde
// 	setPixelColor(12,0,0,255);//Rojo
// 	setPixelColor(13,0,255,0);//Verde
// 	setPixelColor(14,255,0,0);//Rojo
// 	setPixelColor(15,0,255,0);//Verde
     setBrightness(40);
     //pixelShow();

   LCD_Init();
   LCD_Clear(0xE941);
   LCD_Bitmap(0,0,320,240,fondoSpace);
   LCD_Bitmap(0,0,26,42,carrito);

   //inicializar buffer de envío
   aTxBuffer[0]=1;
   aTxBuffer[1]=2;
   aTxBuffer[2]=3;
   aTxBuffer[3]=4;
   //instrucción para que el esclavo esté antento ante algún llamado
   if(HAL_I2C_EnableListen_IT(&hi2c1) != HAL_OK){
 	  Error_Handler();
   }


  //Implemetación de la SD
  /*************************INICIO EJEMPLO SD ***************/
  /*Waiting for the Micro SD module to initialize*/
  /*
  HAL_Delay(500);
  //Montamos el sistema de archivos
  fres= f_mount(&fs, "/", 0);
  if (fres == FR_OK){
	  transmit_uart("Micro SD card is mountes successfully!\r\n");
  } else if (fres != FR_OK){
	  transmit_uart("Micro SD card's mount error!\r\n");
  }

 //Abrimos el archivo en modo escritura y lectura, y append
  fres = f_open(&fil, "fondo_inicio.txt", FA_OPEN_APPEND | FA_WRITE | FA_READ);
  if (fres == FR_OK){
	  transmit_uart("File opened dor reading.\r\n");
  } else if (fres != FR_OK){
	  transmit_uart ("File was not opened for reading.! \r\n");
  }
  //Escribir en el archivo abierto
  for(uint8_t i=0; i<1; i++){
	  f_puts("",&fil);
  }

 //Cerramos el archivo
  fres = f_close(&fil);
  if(fres == FR_OK){
	  transmit_uart("The file is closed. \r\n");
  } else if (fres != FR_OK){
	  transmit_uart("The file was not closed. \r\n");
  }

  //Abrimos el modo lectura
  fres = f_open(&fil, "prueba_gusano.txt", FA_READ);
  if (fres == FR_OK){
	  transmit_uart("File opened for reading. \r\n");
  } else if (fres != FR_OK){
	  transmit_uart("File was not opened for reading. \r\n");
  }
  //Leemos el archivo
  while(f_gets(buffer, sizeof(buffer), &fil)){
	  char mRd[100];
	  sprintf(mRd, "%s", buffer);
	  transmit_uart(mRd);
  }
  //Cerramos el archivo
  fres = f_close(&fil);
  if (fres == FR_OK){
	  transmit_uart("The file is closed \r\n");
  } else if (fres != FR_OK){
	  transmit_uart("The file was not closed. \r\n");
  }
  //Desmontamos el sistema de archivos
  f_mount(NULL, "", 1);
  if (fres == FR_OK){
	  transmit_uart("The Miro SD card is unmounted! \r\n");
  } else if (fres != FR_OK){
	  transmit_uart("The Miro SD card was not unmounted!  \r\n");
  }*/
  /*************************FIN DE EJEMPLO DE LA SD ***************/

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  // --- CANAL 9 (Rank 1) ---
			HAL_ADC_Start(&hadc1); // Inicia la conversión
			if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) { // Espera hasta 10ms a que termine
				adc_buffer[0] = HAL_ADC_GetValue(&hadc1); // Guarda el valor
			}

			// --- CANAL 10 (Rank 2) ---
			HAL_ADC_Start(&hadc1);
			if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
				adc_buffer[1] = HAL_ADC_GetValue(&hadc1);
			}

			// --- CANAL 12 (Rank 3) ---
			HAL_ADC_Start(&hadc1);
			if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
				adc_buffer[2] = HAL_ADC_GetValue(&hadc1);
			}

			// --- CANAL 13 (Rank 4) ---
			HAL_ADC_Start(&hadc1);
			if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
				adc_buffer[3] = HAL_ADC_GetValue(&hadc1);
			}

			HAL_ADC_Stop(&hadc1); // Opcional: Detiene el ADC hasta el siguiente ciclo



	  // --- LECTURA SECUENCIAL DEL ADC (Tu lógica actual)

	  		// Flag para refrescar los neopixels solo si hubo cambios
	  		uint8_t actualizar_leds = 0;
	  		uint32_t tick_actual = HAL_GetTick();

	  		// --- PROCESAMIENTO NO BLOQUEANTE DE CANALES ---
	  		for (int i = 0; i < 4; i++) {
	  			int base_led = i * 4; // Determina el bloque de 4 LEDs para este canal

	  			// CASO 1: Mayor a 50 -> Encender 3ro y 4to en Rojo inmediatamente
	  			if (adc_buffer[i] > 2100) {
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
	  			else if (adc_buffer[i] < 2100) {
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
	  				for (int i = 0; i < 4; i++) {
	  					// Revisamos si el bit 'i' está en 1 en nuestra variable de estado
	  					if (estado_canales_i2c & (1 << i)) {
	  						// El bit está en 1 -> Dibujar el carrito en su coordenada correspondiente
	  						FillRect(carrito_X[i], carrito_Y[i], CARRO_ANCHO, CARRO_ALTO, COLOR_GRIS);
	  					}
	  					else {
	  						// El bit está en 0 -> Borrar el carrito pintando un rectángulo gris encima
	  						// NOTA: Asegúrate de que el nombre de esta función coincida con el de tu librería LCD

	  						LCD_Bitmap(carrito_X[i], carrito_Y[i], CARRO_ANCHO, CARRO_ALTO, carrito);
	  					}
	  				}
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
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

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV8;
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

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_10;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_12;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_13;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  hi2c1.Init.OwnAddress1 = 48;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM8 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM8_Init(void)
{

  /* USER CODE BEGIN TIM8_Init 0 */

  /* USER CODE END TIM8_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM8_Init 1 */

  /* USER CODE END TIM8_Init 1 */
  htim8.Instance = TIM8;
  htim8.Init.Prescaler = 0;
  htim8.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim8.Init.Period = 105-1;
  htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim8.Init.RepetitionCounter = 0;
  htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim8) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim8, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim8) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim8, &sMasterConfig) != HAL_OK)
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
  if (HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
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
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim8, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM8_Init 2 */

  /* USER CODE END TIM8_Init 2 */
  HAL_TIM_MspPostInit(&htim8);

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
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 3, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, LCD_RST_Pin|LCD_D1_Pin|LED_PRUEBA_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LCD_RD_Pin|LCD_WR_Pin|LCD_RS_Pin|LCD_D7_Pin
                          |LCD_D0_Pin|LCD_D2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin|LCD_D6_Pin|LCD_D3_Pin|LCD_D5_Pin
                          |LCD_D4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(SD_SS_GPIO_Port, SD_SS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : LCD_RST_Pin LCD_D1_Pin LED_PRUEBA_Pin */
  GPIO_InitStruct.Pin = LCD_RST_Pin|LCD_D1_Pin|LED_PRUEBA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_RD_Pin LCD_WR_Pin LCD_RS_Pin LCD_D7_Pin
                           LCD_D0_Pin LCD_D2_Pin */
  GPIO_InitStruct.Pin = LCD_RD_Pin|LCD_WR_Pin|LCD_RS_Pin|LCD_D7_Pin
                          |LCD_D0_Pin|LCD_D2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_CS_Pin LCD_D6_Pin LCD_D3_Pin LCD_D5_Pin
                           LCD_D4_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|LCD_D6_Pin|LCD_D3_Pin|LCD_D5_Pin
                          |LCD_D4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : SD_SS_Pin */
  GPIO_InitStruct.Pin = SD_SS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(SD_SS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
//Cuando termine alguna lectura, volver a colocar listo la escucha a algun llamado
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
		// --- DESGLOSAR LOS BITS EN EL ARREGLO DE TRANSMISIÓN ---
		// Extraemos el estado de cada bit individual de "estado_canales_i2c" (0 o 1)
		aTxBuffer[0] = (estado_canales_i2c & (1 << 0)) ? 1 : 0; // Estado Canal 9
		aTxBuffer[1] = (estado_canales_i2c & (1 << 1)) ? 1 : 0; // Estado Canal 10
		aTxBuffer[2] = (estado_canales_i2c & (1 << 2)) ? 1 : 0; // Estado Canal 12
		aTxBuffer[3] = (estado_canales_i2c & (1 << 3)) ? 1 : 0; // Estado Canal 13

		// Transmitimos los 4 bytes ordenados al Maestro
		if (HAL_I2C_Slave_Seq_Transmit_IT(&hi2c1, (uint8_t*) aTxBuffer, 4, I2C_FIRST_AND_LAST_FRAME) != HAL_OK) {
			Error_Handler();
		}
	}
}

void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *I2cHandle) {
    if (aRxBuffer[0] == 83) {
    	HAL_GPIO_TogglePin(LED_PRUEBA_GPIO_Port, LED_PRUEBA_Pin);
    }


    aRxBuffer[0] = 0x00;
    HAL_I2C_EnableListen_IT(I2cHandle);
}

void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *I2cHandle){
	//se podria colocar logica para saber si se transmitireon lso datos
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *I2cHandle) {
    /* Error_Handler() function is called when error occurs.
     * 1- When Slave doesn't acknowledge its address, Master restarts communication.
     * 2- When Master doesn't acknowledge the last data transferred, Slave doesn't care in this example.
     */
    if (HAL_I2C_GetError(I2cHandle) != HAL_I2C_ERROR_AF) {
        Error_Handler();
    }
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
