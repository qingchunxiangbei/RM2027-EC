/**
  ******************************************************************************
  * @file    pid.h
  * @brief   通用 PID 控制器（位置式，带抗积分饱和 + 微分先行）
  *
  * 为什么单独抽出来：
  *   底盘速度环、云台角度环都要用，但两者的量纲、限幅完全不同。
  *   做成一个与硬件无关的纯结构体，就能在 PC 上跑单元测试，
  *   不用每次都烧板子试参数。
  ******************************************************************************
  */
#ifndef PID_H
#define PID_H

#include <stdint.h>

typedef struct
{
    /* 参数 */
    float kp;
    float ki;
    float kd;

    /* 输出限幅：对应 PWM 占空比范围，或舵机角度范围 */
    float out_min;
    float out_max;

    /* 积分限幅：防止误差长期存在时积分项无限增长（积分饱和） */
    float integral_min;
    float integral_max;

    /* 内部状态 */
    float integral;       /* 累计积分 */
    float prev_measured;  /* 上一次的测量值，用于微分先行 */
    float out;            /* 上一次输出，便于调试观测 */
    uint8_t inited;       /* 是否已经用第一帧测量值初始化过 */
} pid_t;

/**
  * @brief  初始化 PID
  * @param  p          控制器实例
  * @param  kp,ki,kd   三个参数
  * @param  out_min    输出下限（例如 -1000，或 0）
  * @param  out_max    输出上限（例如 +1000）
  * @param  i_limit    积分项限幅（绝对值），填 0 表示用输出范围
  */
void  pid_init(pid_t *p, float kp, float ki, float kd,
               float out_min, float out_max, float i_limit);

/**
  * @brief  清空内部状态（切换模式、急停恢复时必须调用）
  */
void  pid_reset(pid_t *p);

/**
  * @brief  执行一次控制计算
  * @param  p         控制器实例
  * @param  setpoint  目标值
  * @param  measured  测量值
  * @param  dt        距上次调用的时间，单位秒（必须 > 0）
  * @return 控制输出，已限幅在 [out_min, out_max]
  *
  * 注意：dt 要用真实经过的时间，不能用固定常数。
  *       任务被高优先级打断时，固定 dt 会让微分项失真。
  */
float pid_update(pid_t *p, float setpoint, float measured, float dt);

#endif /* PID_H */
