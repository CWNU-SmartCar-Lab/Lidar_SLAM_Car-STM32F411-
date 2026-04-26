#include "step.h"
#include <math.h>

#define STEP_MODE_NONE  0
#define STEP_MODE_RAMP  1
#define STEP_MODE_SINE  2

static uint8_t step_mode = STEP_MODE_NONE;
static uint8_t step_enable = 1;
static uint32_t step_timer = 0;

static float ramp_target = 200.0f;
static float ramp_rise_ms = 1000.0f;
static float ramp_hold_ms = 1000.0f;
static float ramp_fall_ms = 1000.0f;
static float ramp_rest_ms = 1000.0f;

static float sine_amplitude = 200.0f;
static float sine_period_ms = 1000.0f;
static float sine_offset = 0.0f;

static float step_target = 200.0f;
static float step_high_ms = 2000.0f;
static float step_low_ms = 2000.0f;

void step_init(void)
{
    step_enable = 1;
    step_timer = 0;
    step_mode = STEP_MODE_NONE;
}

void step_set_mode(uint8_t mode)
{
    step_mode = mode;
    step_timer = 0;
}

void step_set_ramp_param(float target, float rise_ms, float hold_ms, float fall_ms, float rest_ms)
{
    ramp_target = target;
    ramp_rise_ms = rise_ms;
    ramp_hold_ms = hold_ms;
    ramp_fall_ms = fall_ms;
    ramp_rest_ms = rest_ms;
}

void step_set_sine_param(float amplitude, float period_ms, float offset)
{
    sine_amplitude = amplitude;
    sine_period_ms = period_ms;
    sine_offset = offset;
}

void step_set_step_param(float target, float high_ms, float low_ms)
{
    step_target = target;
    step_high_ms = high_ms;
    step_low_ms = low_ms;
}

void step_update(void)
{
    if (!step_enable) return;
    step_timer += 20;
}

float step_get_target(void)
{
    if (step_mode == STEP_MODE_RAMP)
    {
        float cycle_time = ramp_rise_ms + ramp_hold_ms + ramp_fall_ms + ramp_rest_ms;
        uint32_t t = step_timer % (uint32_t)cycle_time;

        if (t < ramp_rise_ms)
        {
            return ramp_target * (t / ramp_rise_ms);
        }
        else if (t < ramp_rise_ms + ramp_hold_ms)
        {
            return ramp_target;
        }
        else if (t < ramp_rise_ms + ramp_hold_ms + ramp_fall_ms)
        {
            return ramp_target * (1.0f - (t - ramp_rise_ms - ramp_hold_ms) / ramp_fall_ms);
        }
        else
        {
            return 0.0f;
        }
    }
    else if (step_mode == STEP_MODE_SINE)
    {
        float angle = 2.0f * (float)M_PI * (step_timer % (uint32_t)sine_period_ms) / sine_period_ms;
        return sine_offset + sine_amplitude * sinf(angle);
    }
    else if (step_mode == STEP_MODE_STEP)
    {
        float cycle_time = step_high_ms + step_low_ms;
        uint32_t t = step_timer % (uint32_t)cycle_time;

        if (t < step_high_ms)
        {
            return step_target;
        }
        else
        {
            return 0.0f;
        }
    }

    return 0.0f;
}