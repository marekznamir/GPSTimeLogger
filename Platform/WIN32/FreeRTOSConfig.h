/*
 * FreeRTOS Kernel V10.6.2 - WIN32 Simulator Configuration
 *
 * Mirrors application-level settings from Platform/STM32/Core/Inc/FreeRTOSConfig.h
 * without Cortex-M / STM32HAL / CMSIS-RTOS v2 dependencies.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

/*-----------------------------------------------------------
 * Application specific definitions (aligned with STM32).
 *----------------------------------------------------------*/

#define configUSE_PREEMPTION                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0 /* Must be 0 when configMAX_PRIORITIES > 32 */
#define configSUPPORT_STATIC_ALLOCATION          1 /* Requires vApplicationGetIdleTaskMemory / vApplicationGetTimerTaskMemory */
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configUSE_IDLE_HOOK                      1 /* Requires vApplicationIdleHook() - call Sleep(1) to avoid 100% CPU usage */
#define configUSE_TICK_HOOK                      0
#define configTICK_RATE_HZ                       ((TickType_t)1000)
#define configMAX_PRIORITIES                     ( 56 )
#define configMINIMAL_STACK_SIZE                 ((uint16_t)128)
/* 64-bit Win32 uses 8-byte pointers/StackType_t; STM32 uses 4096 bytes */
#define configTOTAL_HEAP_SIZE                    ((size_t)(32 * 1024))
#define configMAX_TASK_NAME_LEN                  ( 16 )
#define configHEAP_CLEAR_MEMORY_ON_FREE          0
#define configUSE_TRACE_FACILITY                 1
#define configUSE_16_BIT_TICKS                   0 /* Keep TickType_t 32-bit on both WIN32 and STM32 */
#define configIDLE_SHOULD_YIELD                  1
#define configUSE_MUTEXES                        1
#define configQUEUE_REGISTRY_SIZE                8
#define configCHECK_FOR_STACK_OVERFLOW           2 /* Requires vApplicationStackOverflowHook() */
#define configUSE_RECURSIVE_MUTEXES              1
#define configUSE_MALLOC_FAILED_HOOK             1 /* Requires vApplicationMallocFailedHook() */
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_MINI_LIST_ITEM                 1
#define configUSE_SB_COMPLETED_CALLBACK          0
#define configMESSAGE_BUFFER_LENGTH_TYPE         size_t

/* Co-routine definitions. */
#define configUSE_CO_ROUTINES                    0
#define configMAX_CO_ROUTINE_PRIORITIES          ( 2 )

/* Software timer definitions. */
#define configUSE_TIMERS                         1
#define configTIMER_TASK_PRIORITY                ( 2 )
#define configTIMER_QUEUE_LENGTH                 10
#define configTIMER_TASK_STACK_DEPTH             256

/* Set the following definitions to 1 to include the API function, or zero
 * to exclude the API function (kept identical to STM32). */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskCleanUpResources            0
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTimerPendFunctionCall           1
#define INCLUDE_xQueueGetMutexHolder             1
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_eTaskGetState                    1

/* Normal assert() semantics with file/line reporting on Win32. */
#ifdef __cplusplus
extern "C" {
#endif
void vAssertCalled( const char * pcFile, unsigned long ulLine );
#ifdef __cplusplus
}
#endif

#define configASSERT( x )    if( ( x ) == 0 ) { vAssertCalled( __FILE__, __LINE__ ); }

#endif /* FREERTOS_CONFIG_H */
