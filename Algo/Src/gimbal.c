/**
  ******************************************************************************
  * @file    gimbal.c
  * @brief   云台自稳与舵机映射实现
  ******************************************************************************
  */
#include "gimbal.h"

float gimbal_wrap180(float deg)
{
    /* 用循环而不是 fmod，是为了不引入浮点库依赖，数值也更干净 */
    while (deg > 180.0f)
    {
        deg -= 360.0f;
    }
    while (deg <= -180.0f)
    {
        deg += 360.0f;
    }
    return deg;
}

float gimbal_clamp(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

void gimbal_solve(const gimbal_cfg_t *cfg,
                  float target_yaw, float target_pitch,
                  float chassis_yaw, float chassis_pitch,
                  float *out_yaw, float *out_pitch)
{
    float yaw;
    float pitch;

    if ((cfg == 0) || (out_yaw == 0) || (out_pitch == 0))
    {
        return;
    }

    /* 核心就这一行：世界目标 - 底盘姿态 = 舵机应该转到的相对角度 */
    yaw   = gimbal_wrap180(target_yaw - chassis_yaw);
    pitch = target_pitch - chassis_pitch;

    *out_yaw   = gimbal_clamp(yaw, cfg->servo_min_deg, cfg->servo_max_deg);
    *out_pitch = gimbal_clamp(pitch, cfg->servo_min_deg, cfg->servo_max_deg);
}

float gimbal_deg_to_pulse(const gimbal_cfg_t *cfg, float deg)
{
    float span_deg;
    float span_us;
    float t;
    float d;

    if (cfg == 0)
    {
        return 0.0f;
    }

    span_deg = cfg->servo_max_deg - cfg->servo_min_deg;
    span_us  = cfg->pulse_max_us - cfg->pulse_min_us;

    if (span_deg <= 0.0f)
    {
        return cfg->pulse_min_us;
    }

    d = gimbal_clamp(deg, cfg->servo_min_deg, cfg->servo_max_deg);
    t = (d - cfg->servo_min_deg) / span_deg;   /* 0..1 */

    return cfg->pulse_min_us + (t * span_us);
}

uint32_t gimbal_deg_to_ccr(const gimbal_cfg_t *cfg, float deg, float timer_tick_hz)
{
    float pulse_us;

    if (timer_tick_hz <= 0.0f)
    {
        return 0u;
    }

    pulse_us = gimbal_deg_to_pulse(cfg, deg);

    /* 计数频率为 1MHz 时，1 个计数 = 1us，CCR 直接等于脉宽 */
    return (uint32_t)((pulse_us * timer_tick_hz) / 1000000.0f);
}
