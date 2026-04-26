#include "servo.h"

void servo_init(void)
{
	__HAL_RCC_TIM1_CLK_ENABLE(); // 正确：手动开启时钟

	TIM_MasterConfigTypeDef sMasterConfig = {0};
	TIM_OC_InitTypeDef sConfigOC = {0};

	htim1.Instance = TIM1;
	htim1.Init.Prescaler = 99;
	htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim1.Init.Period = 3332;    // 【修改 1】: 设为 3332。计算公式：100MHz / (99+1) / (3332+1) = 300Hz
	htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim1.Init.RepetitionCounter = 0;
	htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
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
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
	{
		Error_Handler();
	}

	// 确保引脚复用 (PA8) 初始化正常调用
	HAL_TIM_MspPostInit(&htim1);

	HAL_TIM_PWM_Start(&htim1, SERVO_PWM_CH);

	// 【修改 2】: 初始脉宽改为 1500 (对应 1.5ms，即舵机 90 度居中位置)
	__HAL_TIM_SetCompare(&htim1, SERVO_PWM_CH, 1500);

	// 【修改 3】: 必须添加！高级定时器(TIM1/TIM8)必须开启主输出使能(MOE)总闸
	__HAL_TIM_MOE_ENABLE(&htim1);
}

void set_servo_angle(uint16_t angle)
{
	if (angle > 99) angle = 99;
	if (angle < 70) angle = 70;
	// 这里的逻辑不用动，只要宏定义改对就行
	uint32_t pulse = SERVO_MIN_PULSE + (uint32_t)((angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180);
	__HAL_TIM_SetCompare(&htim1, SERVO_PWM_CH, pulse);
}