/**
  ******************************************************************************
  * @file    mecanum.c
  * @brief   麦轮运动学实现
  ******************************************************************************
  */
#include "mecanum.h"

void mecanum_inverse(const chassis_geom_t *g, chassis_vel_t v, wheel_speed_t *out)
{
    float k;
    float r;

    if ((g == 0) || (out == 0))
    {
        return;
    }

    r = g->wheel_radius;
    if (r <= 0.0f)
    {
        /* 半径没配好就直接输出 0，避免除零跑出 inf 把 PID 打爆 */
        out->w[0] = 0.0f;
        out->w[1] = 0.0f;
        out->w[2] = 0.0f;
        out->w[3] = 0.0f;
        return;
    }

    /* k = a + b，四个轮子的转速差都来自这个系数 */
    k = g->half_wheelbase + g->half_track;

    out->w[0] = (v.vx - v.vy - (k * v.wz)) / r;   /* 左前 */
    out->w[1] = (v.vx + v.vy + (k * v.wz)) / r;   /* 右前 */
    out->w[2] = (v.vx + v.vy - (k * v.wz)) / r;   /* 左后 */
    out->w[3] = (v.vx - v.vy + (k * v.wz)) / r;   /* 右后 */
}

void mecanum_forward(const chassis_geom_t *g, wheel_speed_t w, chassis_vel_t *out)
{
    float r;
    float k;

    if ((g == 0) || (out == 0))
    {
        return;
    }

    r = g->wheel_radius;
    k = g->half_wheelbase + g->half_track;
    if ((r <= 0.0f) || (k <= 0.0f))
    {
        out->vx = 0.0f;
        out->vy = 0.0f;
        out->wz = 0.0f;
        return;
    }

    out->vx = (r * 0.25f) * (+w.w[0] + w.w[1] + w.w[2] + w.w[3]);
    out->vy = (r * 0.25f) * (-w.w[0] + w.w[1] + w.w[2] - w.w[3]);
    out->wz = (r / (4.0f * k)) * (-w.w[0] + w.w[1] - w.w[2] + w.w[3]);
}

float mecanum_limit(wheel_speed_t *out, float max_radps)
{
    float peak = 0.0f;
    float scale = 1.0f;
    uint8_t i;

    if ((out == 0) || (max_radps <= 0.0f))
    {
        return 1.0f;
    }

    for (i = 0u; i < 4u; i++)
    {
        float a = (out->w[i] >= 0.0f) ? out->w[i] : -out->w[i];
        if (a > peak)
        {
            peak = a;
        }
    }

    if (peak > max_radps)
    {
        scale = max_radps / peak;
        for (i = 0u; i < 4u; i++)
        {
            out->w[i] *= scale;
        }
    }

    return scale;
}
