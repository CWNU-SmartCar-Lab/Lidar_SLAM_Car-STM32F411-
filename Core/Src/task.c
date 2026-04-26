#include "task.h"
#include <stdbool.h>
#include <stdio.h>
#include <math.h>
#include "stdint.h"
#include "stm32f4xx_hal.h"
#include "vofa.h"
// #include "pid.h"
#include "step.h"
#include "ladrc.h"

extern uint16_t ms_ticks;
bool execute_flag_1ms = 0, execute_flag_5ms = 0, execute_flag_10ms = 0, execute_flag_20ms = 0, execute_flag_1000ms = 0;
uint16_t execute_1ms_tick = 0, execute_5ms_tick = 0, execute_10ms_tick = 0, execute_20ms_tick = 0, execute_1000ms_tick = 0;

extern TIM_HandleTypeDef htim9;

int16_t speed_l, speed_r;
float step_target = 0;
static void task_1ms(void)
{
    if (!execute_flag_1ms) return;
    execute_1ms_tick = ms_ticks;

    get_speed(&speed_r, &speed_l);




    float measure_l = (float)-speed_l;
    float measure_r = (float)-speed_r;
    LADRC_Loop(&left_motor_ladrc, &left_motor_ladrc.target, &measure_l);
    LADRC_Loop(&right_motor_ladrc, &right_motor_ladrc.target, &measure_r);

    float left_out = left_motor_ladrc.u;
    float right_out = right_motor_ladrc.u;




    set_motor_throttle(
        clip(-7000, left_out, 7000),
        clip(-7000, -(right_out), 7000)
    );


    execute_flag_1ms = 0;
}

static void task_5ms(void)
{
    if (!execute_flag_5ms) return;
    execute_5ms_tick = ms_ticks;




    execute_flag_5ms = 0;
}

static void task_10ms(void)
{
    if (!execute_flag_10ms) return;
    execute_10ms_tick = ms_ticks;

    // step_update();
    // step_target = step_get_target();

    if (CMD_structure.recieved_complete_flag)
    {
        CMD_structure.recieved_complete_flag = 0;
        vofa_command_transfer(&CMD_structure);
        vofa_command_execute(&CMD_structure);
    }


    execute_flag_10ms = 0;
}

static void task_20ms(void)
{
    if (!execute_flag_20ms) return;
    execute_20ms_tick = ms_ticks;



    JF_structure.float_data[0] = -(float)speed_l;
    JF_structure.float_data[1] = -(float)speed_r;
    JF_structure.float_data[2] = left_motor_ladrc.target;
    JF_structure.float_data[3] = right_motor_ladrc.target;
    JF_structure.float_data[4] = left_motor_ladrc.z1;
    JF_structure.float_data[5] = right_motor_ladrc.z1;
    JF_structure.float_data[6] = left_motor_ladrc.u;
    JF_structure.float_data[7] = right_motor_ladrc.u;

    vofa_justfloat_send(&JF_structure, 8);
    execute_flag_20ms = 0;
}

static void task_1000ms(void)
{
    if (!execute_flag_1000ms) return;
    execute_1000ms_tick = ms_ticks;

    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_15);

    execute_flag_1000ms = 0;
}

void task_init(void)
{
    HAL_TIM_Base_Start_IT(&htim9);
    encoder_init();
    motor_init();
    servo_init();

    // step_init();
    // step_set_mode(STEP_MODE_RAMP);
    // step_set_ramp_param(80.0f, 1000.0f, 3000.0f, 1000.0f, 3000.0f);

    HAL_UART_Receive_DMA(&huart1, CMD_structure.uart_rx_data_packet, UART_BUFFER_SIZE);

    LADRC_Init(&left_motor_ladrc);
    LADRC_Init(&right_motor_ladrc);

    left_motor_ladrc.wc = 51.64f;
    left_motor_ladrc.w0 = 159.13f;

    right_motor_ladrc.wc = 51.64f;
    right_motor_ladrc.w0 = 159.13f;

    left_motor_ladrc.b0 = 676.0f;
    right_motor_ladrc.b0 = 676.0f;

    left_motor_ladrc.h = 0.001f;
    right_motor_ladrc.h = 0.001f;

    left_motor_ladrc.r = 124.0f;
    right_motor_ladrc.r=124.0f;


    LADRC_REST(&left_motor_ladrc);
    LADRC_REST(&right_motor_ladrc);

    set_servo_angle(85.4);
    vofa_init(&CMD_structure, &JF_structure);
}

void execute_tasks(void)
{
    if (ms_ticks % 1 == 0 && ms_ticks != execute_1ms_tick) execute_flag_1ms = 1;
    if (ms_ticks % 5 == 0 && ms_ticks != execute_5ms_tick) execute_flag_5ms = 1;
    if (ms_ticks % 10 == 0 && ms_ticks != execute_10ms_tick) execute_flag_10ms = 1;
    if (ms_ticks % 20 == 0 && ms_ticks != execute_20ms_tick) execute_flag_20ms = 1;
    if (ms_ticks % 1000 == 0 && ms_ticks != execute_1000ms_tick) execute_flag_1000ms = 1;

    task_1ms();
    task_5ms();
    task_10ms();
    task_20ms();
    task_1000ms();
}