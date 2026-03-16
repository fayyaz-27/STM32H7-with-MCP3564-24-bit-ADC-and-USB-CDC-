/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "usb_device.h"

#include <string.h>


/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <unistd.h>


#include "usbd_cdc_if.h"

#include "mcp3564.h"
#include <stdio.h>
#include <stdbool.h>


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

typedef enum {
    MODE_IDLE = 0,
    MODE_SINGLE,
    MODE_BULK
} usb_mode_t;

volatile usb_mode_t mode = MODE_IDLE;
volatile uint32_t bulk_start_time = 0;

volatile char usb_cmd_buffer[64];
volatile bool cmd_ready = false;


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */

#define MCP3561_CHIP_SELECT_GPIO_Port GPIOC
#define MCP3561_CHIP_SELECT_GPIO_Pin GPIO_PIN_10


volatile uint32_t adc_val;
volatile bool setup_done;
volatile bool drdy_ready;
volatile uint8_t scan_idx = 0;
volatile bool frame_ready = false;

volatile uint32_t frame_start = 0;
volatile uint32_t frame_end = 0;
volatile bool frame_timing_ready = false;

uint32_t delta_cycles;

float frame_us;

bool first_frame = true;



uint32_t cpu_freq;
uint32_t target_cycles_1ms;


volatile float voltage_array[4] = {0};






/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//
int _write(int file, char *data, int len)
{
    uint8_t result;

    if (file == STDOUT_FILENO || file == STDERR_FILENO)
    {
        do
        {
            result = CDC_Transmit_HS((uint8_t *)data, len);
        } while (result == USBD_BUSY);

        // optional: if (result == USBD_FAIL) { return 0; }
        return len;
    }

    return 0;
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */


	setup_done = false;
	drdy_ready = false;



  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  cpu_freq = HAL_RCC_GetHCLKFreq();
  target_cycles_1ms = cpu_freq / 1000;   // exact 1ms in cycles


  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */



  MCP3561_Reset(&hspi1);
  HAL_Delay(10);
  MCP3561_PrintRegisters(&hspi1);
  printf("\n");

  MCP3561_Init(&hspi1);
  printf("\n");
  HAL_Delay(10);
  MCP3561_PrintRegisters(&hspi1);
  printf("\n");

  setup_done = true;

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    // --- Timing setup ---
    uint32_t cpu_freq = HAL_RCC_GetHCLKFreq();  // in Hz
    uint32_t target_cycles_250us = (uint32_t)(cpu_freq * 0.00025f);  // cycles for 250 µs

    uint32_t start, end;
    uint32_t delta_cycles;
    float delta_us;

    int ms_cycle = 0;

//    float voltage_array[4];

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

//	  uint8_t msg[] = "Hello USB!\r\n";
//	    CDC_Transmit_HS(msg, sizeof(msg)-1);  // Note: _HS not _FS
//	    HAL_Delay(1000);

//	  	  printf("\nhi world\n");

//	  	HAL_Delay(1000);

/*
	  	  	ms_cycle++;   // count each 1 ms window
	        //printf("\n--- Cycle %d (1 ms window) ---\n", ms_cycle);

	        start = DWT->CYCCNT;

	        float cal_voltage = 0.0f;


	        for (int i = 0; i < 4; i++)
	             {
	       //          start = DWT->CYCCNT;
	        	//drdy_ready = false;
//	                 MCP3561_ReadADCData(&hspi1);

	                 //cal_voltage = (5.0f / 16777216.0f) * adc_val;
//	                 printf("checkpoint\n");
	                 while(!drdy_ready);
//	                 HAL_Delay(1);
//	                 drdy_ready = true;
//	                 printf("checkpoint-2\n");

	                 voltage_array[i] = (5.0f / 16777216.0f) * adc_val;
//	                 printf("RAW = 0x%08lX  VOLT = %.6f\r\n", adc_val, voltage_array[0]);



	                 end = DWT->CYCCNT;
	                 delta_cycles = end - start;
	                 delta_us = (float)delta_cycles * 1e6f / cpu_freq;
	                 drdy_ready = false;

	       //          printf("Read %d: /\\ t = %.2f us | Voltage=%.4f V\n",
	       //                 i + 1, delta_us, cal_voltage);

	                 // wait until exactly 250 µs has passed since start
	                 //while ((DWT->CYCCNT - start) < target_cycles_250us);
	             }

	        printf("\n\nRead t = %.2f us | Voltage1=%.4f V  | Voltage2=%.4f V | Voltage3=%.4f V | Voltage4=%.4f V  \n",
	                               delta_us, voltage_array[0], voltage_array[1], voltage_array[2], voltage_array[3]);

//            printf("\nRAW = 0x%08lX  VOLT = %.6f\r\n", adc_val, voltage_array[0]);
//
////
//
//	        printf("\n\nRead t = %.2f us | Voltage1 = %.4f V  \n", delta_us, voltage_array[0]);

//	        	    HAL_Delay(500);

*/
/*
	  uint32_t frame_start = DWT->CYCCNT;
	      uint32_t frame_end;
	      uint32_t frame_cycles;
	      float frame_us;

	      if (frame_ready)
	      {
	          frame_ready = false;

	          float v0 = voltage_array[0];
	          float v1 = voltage_array[1];
	          float v2 = voltage_array[2];
	          float v3 = voltage_array[3];

	          frame_end = DWT->CYCCNT;
	          frame_cycles = frame_end - frame_start;
	          frame_us = ((float)frame_cycles * 1e6f) / cpu_freq;

	          printf("CH0=%.4f | CH1=%.4f | CH2=%.4f | CH3=%.4f | time=%.2f us\r\n",
	                 v0, v1, v2, v3, frame_us);
	      }

	      // Hard wait to enforce 1ms frame rate
	      while ((DWT->CYCCNT - frame_start) < target_cycles_1ms);

	      */


	  /* working code
	  if (frame_ready)
	      {
	          frame_ready = false;

	          // First frame just initializes the timer
	          if (first_frame)
	          {
	              frame_start = DWT->CYCCNT;
	              first_frame = false;
	              continue;
	          }

	          // Mark end of scan
	          frame_end = DWT->CYCCNT;

	          delta_cycles = frame_end - frame_start;
	          frame_us = (float)delta_cycles * 1e6f / cpu_freq;

	          printf("CH0=%.4f | CH1=%.4f | CH2=%.4f | CH3=%.4f | time=%.2f us\r\n",
	                 voltage_array[0],
	                 voltage_array[1],
	                 voltage_array[2],
	                 voltage_array[3],
	                 frame_us);

	          // Prepare for next frame
	          frame_start = DWT->CYCCNT;

	          //  Hard lock to 1ms total frame time
	          while ((DWT->CYCCNT - frame_start) < target_cycles_1ms);
	      }
*/

	  // ----- Handle incoming command -----
	     if (cmd_ready)
	     {
	         cmd_ready = false;

	         if (strncmp((char*)usb_cmd_buffer, "SEND_DATA", 9) == 0)
	         {
	             mode = MODE_SINGLE;
	         }
	         else if (strncmp((char*)usb_cmd_buffer, "SEND_BULK", 9) == 0)
	         {
	             mode = MODE_BULK;
	             bulk_start_time = HAL_GetTick();  // start 5 min timer
	         }
	         else
	         {
	             mode = MODE_IDLE;
	         }
	     }

	     // ----- Frame ready from interrupt -----
	     if (frame_ready)
	     {
	         frame_ready = false;

	         float v0 = voltage_array[0];
	         float v1 = voltage_array[1];
	         float v2 = voltage_array[2];
	         float v3 = voltage_array[3];

	         // Measure frame timing
	         frame_end = DWT->CYCCNT;
	         delta_cycles = frame_end - frame_start;
	         frame_us = (float)delta_cycles * 1e6f / cpu_freq;
	         frame_start = DWT->CYCCNT;

	         if (mode == MODE_SINGLE)
	         {
	             printf("\nCH0=%.4f | CH1=%.4f | CH2=%.4f | CH3=%.4f | time=%.2f us\r\n",
	                    v0, v1, v2, v3, frame_us);

	             // single-shot ends after 1 frame
	             mode = MODE_IDLE;
	         }
	         else if (mode == MODE_BULK)
	         {
	             printf("\nCH0=%.4f | CH1=%.4f | CH2=%.4f | CH3=%.4f | time=%.2f us\r\n",
	                    v0, v1, v2, v3, frame_us);

	             // stop after 5 minutes
	             if ((HAL_GetTick() - bulk_start_time) >= 300000)
	             {
	                 mode = MODE_IDLE;
	                 printf("\nBULK_DONE\r\n");
	             }

//	             1 minute -> 60000
//	             5 minutes -> 300000
//	             10 minutes -> 600000
//	             30 seconds -> 30000
	         }
	     }

	     // Enforce 1ms pacing
	     while ((DWT->CYCCNT - frame_start) < target_cycles_1ms);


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

  /*AXI clock gating */
  RCC->CKGAENR = 0xE003FFFF;

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 2;
  RCC_OscInitStruct.PLL.PLLN = 120;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 10;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 0x0;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi1.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi1.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi1.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi1.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi1.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi1.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC10 */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PC11 */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */



//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
//{
//    if ( GPIO_Pin == GPIO_PIN_11) {
//    	if(setup_done){
//    		uint8_t val[5] = {0,0,0,0,0};
//    		uint8_t cmd[5] = {0,0,0,0,0};
//    		cmd[0] = MCP3561_SREAD_DATA_COMMAND;
//    		HAL_GPIO_WritePin(MCP3561_CHIP_SELECT_GPIO_Port, MCP3561_CHIP_SELECT_GPIO_Pin, 0);
//    		// non-blocking "HAL_SPI_TransmitReceive_IT" does not work
//    		// because we need to create CS signal manually
//    		// the timout therefore must not be greater than 1/fs
//    		// e.g. at 300 Hz --> 3ms
//    		HAL_SPI_TransmitReceive(&hspi1, &cmd[0], &val[0], 5, 1);
//    		HAL_GPIO_WritePin(MCP3561_CHIP_SELECT_GPIO_Port, MCP3561_CHIP_SELECT_GPIO_Pin, 1);
//    		adc_val = (val[1] << 16) | (val[2] << 8) | val[3];
//    		drdy_ready = true;
//    	}
//    }
//}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_11 && setup_done)
    {
        uint8_t val[5] = {0};
        uint8_t cmd[5] = { MCP3561_SREAD_DATA_COMMAND };

        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_RESET);
        HAL_SPI_TransmitReceive(&hspi1, cmd, val, 5, 2);
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10, GPIO_PIN_SET);

        uint32_t raw = (val[1]<<16)|(val[2]<<8)|val[3];
        voltage_array[scan_idx] = (5.0f / 16777216.0f) * raw;

        scan_idx++;

        if (scan_idx >= 4)
        {
            scan_idx = 0;
            frame_ready = true;   //  whole scan cycle completed
        }
    }
}





/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
