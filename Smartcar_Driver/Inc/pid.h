//
// Created by Qing on 26-4-17.
//

#ifndef PID_H__
#define PID_H__

#define MID_ANGLE 89.5f

typedef struct Velocity_PID_structure{
    float error_last;
    float error;
    float error_all;
    float expect_velocity;
    float Kp;
    float Ki;
    float output;
}Velocity_PID_structure;

typedef struct{
    float Kp;
    float Ki;
    float Kd;
    float target;
    float feedback;
    float error;
    float error_last;
    float error_last2;
    float output;
    float test;
}Incremental_PID_structure;



float clip(float a, float x, float b);
void velocity_pid_init(Velocity_PID_structure *ptr_structure, float Kp, float Ki);

void velocity_pid_calculate(Velocity_PID_structure *ptr_structure, float speed_l, float speed_r);
extern Velocity_PID_structure velocity_pid_structure;

void incremental_pid_init(Incremental_PID_structure *ptr_structure, float Kp, float Ki, float Kd);
void incremental_pid_calculate(Incremental_PID_structure *ptr_structure, float target, float feedback);
extern Incremental_PID_structure left_motor_pid;
extern Incremental_PID_structure right_motor_pid;


#endif
