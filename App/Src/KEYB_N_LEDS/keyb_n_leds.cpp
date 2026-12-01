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

constexpr uint8_t NUM_BUTTONS = 6;
constexpr uint8_t DEBOUNCE_SAMPLES = 3; // 3 * (3 COM * 3 ms) = 27 ms

uint16_t CURR_COM_PIN = COM0_Pin;
bool btn_stable_state[NUM_BUTTONS] = {false};
uint8_t btn_cnt[NUM_BUTTONS] = {0};

void process_button(uint8_t btn_id, GPIO_PinState pin_state)
{
    bool raw_pressed = (pin_state == GPIO_PIN_RESET);

    if(raw_pressed != btn_stable_state[btn_id])
    {
        if(++btn_cnt[btn_id] >= DEBOUNCE_SAMPLES)
        {
            btn_stable_state[btn_id] = raw_pressed;
            btn_cnt[btn_id] = 0;

            if(raw_pressed)
            {
                osMessageQueuePut(buttonQueueHandle, &btn_id, 0, 0);
            }
        }
    }
    else
    {
        btn_cnt[btn_id] = 0;
    }
}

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

    osDelay(3);

    GPIO_PinState sw0 = HAL_GPIO_ReadPin(SW0_GPIO_Port, SW0_Pin);
    GPIO_PinState sw1 = HAL_GPIO_ReadPin(SW1_GPIO_Port, SW1_Pin);

    switch(CURR_COM_PIN)
    {
        case COM0_Pin:
            process_button(PHY_BTN_DOWN, sw0);
            process_button(PHY_BTN_UP,   sw1);
            break;
        case COM1_Pin:
            process_button(PHY_BTN_BACK, sw0);
            process_button(PHY_BTN_OK,   sw1);
            break;
        case COM2_Pin:
            process_button(PHY_BTN_FN,   sw0);
            process_button(PHY_BTN_VIEW, sw1);
            break;
    }
}
