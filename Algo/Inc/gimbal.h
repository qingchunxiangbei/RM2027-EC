/**
  ******************************************************************************
  * @file    gimbal.h
  * @brief   双轴云台：自稳解算 + 舵机脉宽映射
  *
  * 对应电控规则里"能在底盘旋转、俯仰时保持角度近似不变"这 5 分。
  * 原理只有一句话：舵机装在底盘上，它的角度是相对底盘的；
  * 想让它相对地面不动，就得用底盘姿态角做反向补偿。
  ******************************************************************************
  */
#ifndef GIMBAL_H
#define GIMBAL_H

#include <stdint.h>

typedef struct
{
    float servo_min_deg;   /* 机械允许的最小角度，例如 -90 */
    float servo_max_deg;   /* 机械允许的最大角度，例如 +90 */
    float pulse_min_us;    /* servo_min_deg 对应的脉宽，例如 500 */
    float pulse_max_us;    /* servo_max_deg 对应的脉宽，例如 2500 */
} gimbal_cfg_t;

/** 把角度归一化到 (-180, 180]，避免连续转过 360 度后数值无限增大 */
float gimbal_wrap180(float deg);

/** 把 [-limit, limit] 之外的量夹回边界 */
float gimbal_clamp(float v, float lo, float hi);

/**
  * @brief  自稳解算
  * @param  cfg            云台配置（含机械限位）
  * @param  target_yaw     希望云台朝向的世界坐标系角度（度）
  * @param  target_pitch   希望云台俯仰的世界坐标系角度（度）
  * @param  chassis_yaw    当前底盘航向角（度，来自 IMU）
  * @param  chassis_pitch  当前底盘俯仰角（度，来自 IMU）
  * @param  out_yaw        输出的 yaw 舵机角度（相对底盘，度）
  * @param  out_pitch      输出的 pitch 舵机角度（相对底盘，度）
  *
  * 注意：底盘姿态角的正方向必须与舵机角度的正方向一致，
  *       否则补偿会变成"正向放大"，表现为底盘一转云台甩得更厉害。
  *       上板第一件事就是验证这个符号。
  */
void gimbal_solve(const gimbal_cfg_t *cfg,
                  float target_yaw, float target_pitch,
                  float chassis_yaw, float chassis_pitch,
                  float *out_yaw, float *out_pitch);

/** 角度 -> 舵机脉宽（微秒），超出机械限位时夹到边界 */
float gimbal_deg_to_pulse(const gimbal_cfg_t *cfg, float deg);

/**
  * @brief  角度 -> 定时器比较值（CCR）
  * @param  timer_tick_hz 定时器计数频率（预分频后的频率）
  *
  * 例：84MHz / 84 = 1MHz 计数，则 CCR 直接等于脉宽微秒数。
  */
uint32_t gimbal_deg_to_ccr(const gimbal_cfg_t *cfg, float deg, float timer_tick_hz);

#endif /* GIMBAL_H */
