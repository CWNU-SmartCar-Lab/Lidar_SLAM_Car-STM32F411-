#ifndef STEP_H_
#define STEP_H_

#include <stdint.h>

void step_init(void);
void step_update(void);
float step_get_target(void);
void step_set_mode(uint8_t mode);
void step_set_ramp_param(float target, float rise_ms, float hold_ms, float fall_ms, float rest_ms);
void step_set_sine_param(float amplitude, float period_ms, float offset);

#define STEP_MODE_STEP  3
#define STEP_MODE_RAMP  1
#define STEP_MODE_SINE  2

void step_set_step_param(float target, float high_ms, float low_ms);

#endif