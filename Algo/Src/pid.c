/**
  ******************************************************************************
  * @file    pid.c
  * @brief   PID 实现（位置式 + 抗积分饱和 + 微分先行）
  ******************************************************************************
  */
#include "pid.h"

static float clampf(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

void pid_init(pid_t *p, float kp, float ki, float kd,
              float out_min, float out_max, float i_limit)
{
    if (p == 0)
    {
        return;
    }

    p->kp = kp;
    p->ki = ki;
    p->kd = kd;

    p->out_min = out_min;
    p->out_max = out_max;

    /* i_limit 传 0 时，默认用输出范围的绝对值作为积分限幅 */
    if (i_limit <= 0.0f)
    {
        float m = (out_max > -out_min) ? out_max : -out_min;
        i_limit = (m > 0.0f) ? m : 1.0f;
    }
    p->integral_min = -i_limit;
    p->integral_max = i_limit;

    p->integral      = 0.0f;
    p->prev_measured = 0.0f;
    p->out           = 0.0f;
    p->inited        = 0u;
}

void pid_reset(pid_t *p)
{
    if (p == 0)
    {
        return;
    }
    p->integral      = 0.0f;
    p->prev_measured = 0.0f;
    p->out           = 0.0f;
    p->inited        = 0u;
}

float pid_update(pid_t *p, float setpoint, float measured, float dt)
{
    float error;
    float derivative = 0.0f;
    float out;

    if ((p == 0) || (dt <= 0.0f))
    {
        return 0.0f;
    }

    error = setpoint - measured;

    /* 积分项：先累加，再限幅。顺序反了就会有一帧的积分溢出窗口 */
    p->integral += error * dt;
    p->integral = clampf(p->integral, p->integral_min, p->integral_max);

    /* 微分先行：对测量值求导而不是对误差求导。
       这样设定值阶跃时不会产生一个尖峰（微分冲击），
       代价是响应略慢一点，对底盘和云台都更安全。 */
    if (p->inited != 0u)
    {
        derivative = -(measured - p->prev_measured) / dt;
    }
    else
    {
        /* 第一帧没有历史值，微分项强制为 0，否则会打出一个巨大尖峰 */
        p->inited = 1u;
    }
    p->prev_measured = measured;

    out = (p->kp * error) + (p->ki * p->integral) + (p->kd * derivative);
    out = clampf(out, p->out_min, p->out_max);

    p->out = out;
    return out;
}
