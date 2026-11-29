#include "KEYB_N_LEDS/keyb_n_leds.hpp"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "main.h"
#include "stm32h7a3xx.h"
#include "stm32h7xx_hal_gpio.h"

extern osMessageQueueId_t buttonQueueHandle;

void keyb_n_leds_init()
{
    /* 
        temporarily turn off leds
        TBD62786A negates LEDx signal
    */ 

    HAL_GPIO_WritePin(
        GPIOB,
        LED0_Pin | LED1_Pin | LED2_Pin |
        LED3_Pin | LED4_Pin | LED5_Pin,
        GPIO_PIN_SET
    );

    HAL_GPIO_WritePin(COM0_GPIO_Port, COM0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(COM1_GPIO_Port, COM1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(COM2_GPIO_Port, COM2_Pin, GPIO_PIN_RESET);
}

uint16_t CURR_COM_PIN = COM0_Pin;

void keyb_n_leds()
{
    HAL_GPIO_WritePin(GPIOC, CURR_COM_PIN, GPIO_PIN_RESET);
    if(CURR_COM_PIN != COM2_Pin)
    {
        CURR_COM_PIN *= 2; // compiler makes bit shift anyways
    }
    else 
    {
        CURR_COM_PIN = COM0_Pin;
    }
    HAL_GPIO_WritePin(GPIOC, CURR_COM_PIN, GPIO_PIN_SET);

    // GPIO_PIN_3 == SW0_Pin == 0x0008
    // GPIO_PIN_4 == SW1_Pin == 0x0010

    osDelay(10);

    if(HAL_GPIO_ReadPin(SW0_GPIO_Port, SW0_Pin) != GPIO_PIN_SET)
    {
        switch(CURR_COM_PIN)
        {
            case(COM0_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_DOWN, 0, 0);
                break;
            }
            case(COM1_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_BACK, 0, 0);
                break;
            }
            case(COM2_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_FN, 0, 0);
                break;
            }
        }
    }
    else if(HAL_GPIO_ReadPin(SW1_GPIO_Port, SW1_Pin) != GPIO_PIN_SET)
    {
        switch(CURR_COM_PIN)
        {
            case(COM0_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_UP, 0, 0);
                break;
            }
            case(COM1_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_OK, 0, 0);
                break;
            }
            case(COM2_Pin):
            {
                osMessageQueuePut(buttonQueueHandle, &PHY_BTN_VIEW, 0, 0);
                break;
            }
        }
    }
}
