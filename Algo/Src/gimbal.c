/**
  ******************************************************************************
  * @file    gimbal.c
  * @brief   【伪代码 · 你来改】云台自稳与舵机映射实现
  *
  * 说明看头文件 Algo/Inc/gimbal.h：
  *   核心一句话 = 世界目标 - 底盘姿态 = 舵机应转到的相对角度
  * 判卷：bash tools/host_check.sh（test_app 第 [4] 组看 CCR 是否落在 500..2500）
  * 示例：docs/91-答案示例.md 的「gimbal.c」一节（或 git show main:Algo/Src/gimbal.c）
  ******************************************************************************
  */
#include "gimbal.h"

float gimbal_wrap180(float deg)
{
    /* 伪代码：把任意角度归一化到 (-180, 180]
     *   while deg > 180:    deg -= 360
     *   while deg <= -180:  deg += 360
     *   return deg
     *   （用 while 而不是 fmod，不用引数学库）
     */
    (void)deg;
    return 0.0f;
}

float gimbal_clamp(float v, float lo, float hi)
{
    /* 伪代码：
     *   若 v < lo -> return lo
     *   若 v > hi -> return hi
     *   return v
     */
    (void)v;
    (void)lo;
    (void)hi;
    return 0.0f;
}

void gimbal_solve(const gimbal_cfg_t *cfg,
                  float target_yaw, float target_pitch,
                  float chassis_yaw, float chassis_pitch,
                  float *out_yaw, float *out_pitch)
{
    /* 伪代码：
     *   局部变量: float yaw, pitch;
     *   (1) 若 cfg / out_yaw / out_pitch 任一为空 -> return
     *   (2) yaw   = gimbal_wrap180(target_yaw - chassis_yaw)
     *       pitch = target_pitch - chassis_pitch
     *   (3) *out_yaw   = gimbal_clamp(yaw,   cfg->servo_min_deg, cfg->servo_max_deg)
     *       *out_pitch = gimbal_clamp(pitch, cfg->servo_min_deg, cfg->servo_max_deg)
     */
    (void)cfg;
    (void)target_yaw;
    (void)target_pitch;
    (void)chassis_yaw;
    (void)chassis_pitch;
    if (out_yaw != 0)   { *out_yaw = 0.0f; }
    if (out_pitch != 0) { *out_pitch = 0.0f; }
}

float gimbal_deg_to_pulse(const gimbal_cfg_t *cfg, float deg)
{
    /* 伪代码：
     *   局部变量: float span_deg, span_us, t, d;
     *   (1) 若 cfg 为空 -> return 0.0f
     *   (2) span_deg = cfg->servo_max_deg - cfg->servo_min_deg
     *       span_us  = cfg->pulse_max_us  - cfg->pulse_min_us
     *   (3) 若 span_deg <= 0 -> return cfg->pulse_min_us
     *   (4) d = gimbal_clamp(deg, cfg->servo_min_deg, cfg->servo_max_deg)  // 先夹住
     *       t = (d - cfg->servo_min_deg) / span_deg                        // 0..1
     *       return cfg->pulse_min_us + t * span_us
     */
    (void)cfg;
    (void)deg;
    return 0.0f;
}

uint32_t gimbal_deg_to_ccr(const gimbal_cfg_t *cfg, float deg, float timer_tick_hz)
{
    /* 伪代码：
     *   局部变量: float pulse_us;
     *   (1) 若 timer_tick_hz <= 0 -> return 0u
     *   (2) pulse_us = gimbal_deg_to_pulse(cfg, deg)
     *   (3) return (uint32_t)((pulse_us * timer_tick_hz) / 1000000.0f)
     *   1 MHz 计数时 1 个计数 = 1 us，CCR 直接就等于脉宽微秒数
     */
    (void)cfg;
    (void)deg;
    (void)timer_tick_hz;
    return 0u;
}
