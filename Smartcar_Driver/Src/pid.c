//
// Created by Qing on 26-4-17.
//

#include "pid.h"

#include <stdio.h>

Velocity_PID_structure velocity_pid_structure;
Incremental_PID_structure left_motor_pid;
Incremental_PID_structure right_motor_pid;



float clip(const float a, float x, const float b)
{
    x = x < a ? a:x;
    x = x > b ? b:x;
    return x;
}



void velocity_pid_init(Velocity_PID_structure *ptr_structure, const float Kp, const float Ki)
{
    ptr_structure->Kp = Kp;
    ptr_structure->Ki = Ki;
    /*Init all caculate var*/
    ptr_structure->error = 0;
    ptr_structure->error_last = 0;
    ptr_structure->error_all = 0;
    ptr_structure->output = 0;
}



void velocity_pid_calculate(Velocity_PID_structure *ptr_structure, const float speed_l, const float speed_r)
{
    ptr_structure->error = (float)(speed_l + speed_r) * 0.5f - ptr_structure->expect_velocity;
    ptr_structure->error_all += ptr_structure->error;
    ptr_structure->output = clip(-7000, ptr_structure->Kp * ptr_structure->error + ptr_structure->Ki * ptr_structure->error_all, 7000);

    /*积分限幅*/
    if (ptr_structure->error_all > 7000) ptr_structure->error_all = 7000;
    else if (ptr_structure->error_all < -7000) ptr_structure->error_all = -7000;
    /*积分限幅*/

    ptr_structure->error_last = ptr_structure->error;
}

void incremental_pid_init(Incremental_PID_structure *ptr_structure, float Kp, float Ki, float Kd)
{
    ptr_structure->Kp = Kp;
    ptr_structure->Ki = Ki;
    ptr_structure->Kd = Kd;
    ptr_structure->target = 0;
    ptr_structure->feedback = 0;
    ptr_structure->error = 0;
    ptr_structure->error_last = 0;
    ptr_structure->error_last2 = 0;
    ptr_structure->output = 0;
}

void incremental_pid_calculate(Incremental_PID_structure *ptr_structure, float target, float feedback)
{
    float error = target - feedback;
    ptr_structure->test=feedback;
    // printf("incremental_pid_calculate: error = %f\n", error);
    // 增量式 PID: Δu = Kp*(e - e_last) + Ki*e + Kd*(e - 2*e_last + e_last2)
    float delta_u = ptr_structure->Kp * (error - ptr_structure->error_last)
                  + ptr_structure->Ki * error;

    // 累加增量
    ptr_structure->output += delta_u;

    // 输出限幅
    ptr_structure->output = clip(-7000, ptr_structure->output, 7000);

    // 更新历史值
    ptr_structure->error_last2 = ptr_structure->error_last;
    ptr_structure->error_last = error;
    ptr_structure->feedback = feedback;
}
