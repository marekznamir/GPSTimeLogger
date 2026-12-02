#ifndef _PWM_DIMMING_H_
#define _PWM_DIMMING_H_

#include "AppContext.hpp"

#ifdef __cplusplus
extern "C" {
#endif

void pwm_dimming_init()
{
    extern TIM_HandleTypeDef htim2;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
}

void pwm_dimming_set_comp()
{
    extern TIM_HandleTypeDef htim2;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, (DeviceCfg.brightness_level * 4));
}

#ifdef __cplusplus
}
#endif

#endif