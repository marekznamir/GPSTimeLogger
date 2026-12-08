/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
typedef StaticTask_t osStaticThreadDef_t;
typedef StaticQueue_t osStaticMessageQDef_t;
typedef StaticSemaphore_t osStaticSemaphoreDef_t;
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for main_task */
osThreadId_t main_taskHandle;
uint32_t main_taskBuffer[ 2048 ];
osStaticThreadDef_t main_taskControlBlock;
const osThreadAttr_t main_task_attributes = {
  .name = "main_task",
  .cb_mem = &main_taskControlBlock,
  .cb_size = sizeof(main_taskControlBlock),
  .stack_mem = &main_taskBuffer[0],
  .stack_size = sizeof(main_taskBuffer),
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for gps_task */
osThreadId_t gps_taskHandle;
uint32_t gps_taskBuffer[ 1024 ];
osStaticThreadDef_t gps_taskControlBlock;
const osThreadAttr_t gps_task_attributes = {
  .name = "gps_task",
  .cb_mem = &gps_taskControlBlock,
  .cb_size = sizeof(gps_taskControlBlock),
  .stack_mem = &gps_taskBuffer[0],
  .stack_size = sizeof(gps_taskBuffer),
  .priority = (osPriority_t) osPriorityBelowNormal7,
};
/* Definitions for keybnleds_task */
osThreadId_t keybnleds_taskHandle;
uint32_t keybnleds_taskBuffer[ 256 ];
osStaticThreadDef_t keybnleds_taskControlBlock;
const osThreadAttr_t keybnleds_task_attributes = {
  .name = "keybnleds_task",
  .cb_mem = &keybnleds_taskControlBlock,
  .cb_size = sizeof(keybnleds_taskControlBlock),
  .stack_mem = &keybnleds_taskBuffer[0],
  .stack_size = sizeof(keybnleds_taskBuffer),
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for sd_card_task */
osThreadId_t sd_card_taskHandle;
uint32_t sd_card_taskBuffer[ 2048 ];
osStaticThreadDef_t sd_card_taskControlBlock;
const osThreadAttr_t sd_card_task_attributes = {
  .name = "sd_card_task",
  .cb_mem = &sd_card_taskControlBlock,
  .cb_size = sizeof(sd_card_taskControlBlock),
  .stack_mem = &sd_card_taskBuffer[0],
  .stack_size = sizeof(sd_card_taskBuffer),
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for app_queue */
osMessageQueueId_t app_queueHandle;
uint8_t app_queueBuffer[ 32 * sizeof( uint64_t ) ];
osStaticMessageQDef_t app_queueControlBlock;
const osMessageQueueAttr_t app_queue_attributes = {
  .name = "app_queue",
  .cb_mem = &app_queueControlBlock,
  .cb_size = sizeof(app_queueControlBlock),
  .mq_mem = &app_queueBuffer,
  .mq_size = sizeof(app_queueBuffer)
};
/* Definitions for sd_card_queue */
osMessageQueueId_t sd_card_queueHandle;
uint8_t sd_card_queueBuffer[ 16 * sizeof( uint64_t ) ];
osStaticMessageQDef_t sd_card_queueControlBlock;
const osMessageQueueAttr_t sd_card_queue_attributes = {
  .name = "sd_card_queue",
  .cb_mem = &sd_card_queueControlBlock,
  .cb_size = sizeof(sd_card_queueControlBlock),
  .mq_mem = &sd_card_queueBuffer,
  .mq_size = sizeof(sd_card_queueBuffer)
};
/* Definitions for spi_sem */
osSemaphoreId_t spi_semHandle;
osStaticSemaphoreDef_t spiSemControlBlock;
const osSemaphoreAttr_t spi_sem_attributes = {
  .name = "spi_sem",
  .cb_mem = &spiSemControlBlock,
  .cb_size = sizeof(spiSemControlBlock),
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void start_main_task(void *argument);
void start_gps_task(void *argument);
void start_keybnleds_task(void *argument);
void start_sd_card_task(void *argument);

extern void MX_USB_DEVICE_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName);
void vApplicationMallocFailedHook(void);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName)
{
   /* Run time stack overflow checking is performed if
   configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
   called if a stack overflow is detected. */
}
/* USER CODE END 4 */

/* USER CODE BEGIN 5 */
void vApplicationMallocFailedHook(void)
{
   /* vApplicationMallocFailedHook() will only be called if
   configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
   function that will get called if a call to pvPortMalloc() fails.
   pvPortMalloc() is called internally by the kernel whenever a task, queue,
   timer or semaphore is created. It is also called by various parts of the
   demo application. If heap_1.c or heap_2.c are used, then the size of the
   heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
   FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
   to query the size of free heap space that remains (although it does not
   provide information on how the remaining heap might be fragmented). */
}
/* USER CODE END 5 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of spi_sem */
  spi_semHandle = osSemaphoreNew(1, 0, &spi_sem_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of app_queue */
  app_queueHandle = osMessageQueueNew (32, sizeof(uint64_t), &app_queue_attributes);

  /* creation of sd_card_queue */
  sd_card_queueHandle = osMessageQueueNew (16, sizeof(uint64_t), &sd_card_queue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of main_task */
  main_taskHandle = osThreadNew(start_main_task, NULL, &main_task_attributes);

  /* creation of gps_task */
  gps_taskHandle = osThreadNew(start_gps_task, NULL, &gps_task_attributes);

  /* creation of keybnleds_task */
  keybnleds_taskHandle = osThreadNew(start_keybnleds_task, NULL, &keybnleds_task_attributes);

  /* creation of sd_card_task */
  sd_card_taskHandle = osThreadNew(start_sd_card_task, NULL, &sd_card_task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_start_main_task */
/**
  * @brief  Function implementing the main_task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_start_main_task */
void start_main_task(void *argument)
{
  /* init code for USB_DEVICE */
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN start_main_task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END start_main_task */
}

/* USER CODE BEGIN Header_start_gps_task */
/**
* @brief Function implementing the gps_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_gps_task */
void start_gps_task(void *argument)
{
  /* USER CODE BEGIN start_gps_task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END start_gps_task */
}

/* USER CODE BEGIN Header_start_keybnleds_task */
/**
* @brief Function implementing the keybnleds_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_keybnleds_task */
void start_keybnleds_task(void *argument)
{
  /* USER CODE BEGIN start_keybnleds_task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END start_keybnleds_task */
}

/* USER CODE BEGIN Header_start_sd_card_task */
/**
* @brief Function implementing the sd_card_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_start_sd_card_task */
void start_sd_card_task(void *argument)
{
  /* USER CODE BEGIN start_sd_card_task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END start_sd_card_task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

