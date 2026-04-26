#ifndef SERVO_H__
#define SERVO_H__

#include "stm32f4xx_hal.h"
#include "tim.h"

#define SERVO_PWM_CH TIM_CHANNEL_1
#define SERVO_MIN_PULSE 500    // 0.5ms = 0度
#define SERVO_MAX_PULSE 2500   // 2.5ms = 180度

void servo_init(void);
void set_servo_angle(uint16_t angle);

#endif