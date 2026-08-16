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
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "Int_LLCC68.h"
#include "Int_W5500.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LORA_MSG_MAX      255                 /* LLCC68 单包最大长度 */
#define LORA_QUEUE_LEN    8                   /* 汇聚队列深度 */
#define NET_HEARTBEAT_MS  3000                /* 无数据时心跳间隔 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
typedef struct {
  uint16_t len;
  uint8_t  data[LORA_MSG_MAX];
} lora_msg_t;

static QueueHandle_t     s_lora_queue = NULL;  /* LoRa 数据 -> 网络转发 */
static SemaphoreHandle_t s_print_mtx  = NULL;  /* 保护 printf 串口共享 */

volatile uint32_t g_rx_frames = 0;             /* LoRa 收包计数 */
volatile uint32_t g_tx_frames = 0;             /* TCP 转发计数 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* 串口打印加互斥量，防止多任务日志交错 */
static void log_print(const char *s)
{
  if (xSemaphoreTake(s_print_mtx, pdMS_TO_TICKS(100)) == pdTRUE) {
    printf("%s", s);
    xSemaphoreGive(s_print_mtx);
  }
}

/* LoRa 汇聚任务：连续接收 LLCC68 数据并入队 */
static void lora_rx_task(void *arg)
{
  lora_msg_t msg;
  char line[64];
  (void)arg;

  Int_LLCC68_Init();
  Int_LLCC68_set_continuous_receive_mode();
  log_print("[lora] rx task start\n");

  for (;;) {
    msg.len = 0;
    Int_LLCC68_receive(msg.data, &msg.len);
    if (msg.len > 0) {
      g_rx_frames++;
      /* 队列满则丢弃，避免阻塞接收 */
      xQueueSend(s_lora_queue, &msg, 0);
      sprintf(line, "[lora] rx %u bytes\n", (unsigned)msg.len);
      log_print(line);
    } else {
      vTaskDelay(pdMS_TO_TICKS(20));
    }
  }
}

/* 网络转发任务：队列有数据就 TCP 上报，否则发心跳保活 */
static void net_task(void *arg)
{
  lora_msg_t msg;
  char line[80];
  (void)arg;

  Int_W5500_Init();
  log_print("[net] task start\n");

  for (;;) {
    if (xQueueReceive(s_lora_queue, &msg, pdMS_TO_TICKS(NET_HEARTBEAT_MS)) == pdTRUE) {
      Int_W5500_SendData(msg.data, msg.len);
      g_tx_frames++;
      sprintf(line, "[net] forward %u bytes\n", (unsigned)msg.len);
      log_print(line);
    } else {
      Int_W5500_SendData((uint8_t *)"123", 3);
      g_tx_frames++;
    }
  }
}

void vApplicationMallocFailedHook(void) { while (1) ; }
void vApplicationStackOverflowHook(TaskHandle_t t, char *n) { (void)t; (void)n; while (1) ; }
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
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
  /* FreeRTOS 对象：汇聚队列 + 打印互斥量 */
  s_lora_queue = xQueueCreate(LORA_QUEUE_LEN, sizeof(lora_msg_t));
  s_print_mtx  = xSemaphoreCreateMutex();

  xTaskCreate(lora_rx_task, "lora_rx", 256, NULL, configMAX_PRIORITIES - 2, NULL);
  xTaskCreate(net_task,     "net",     512, NULL, configMAX_PRIORITIES - 2, NULL);

  vTaskStartScheduler();  /* 不应返回 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* 调度器启动后不会走到这里 */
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
