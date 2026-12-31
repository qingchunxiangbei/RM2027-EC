/**
  ******************************************************************************
  * @file    mecanum.c
  * @brief   【伪代码 · 你来改】麦轮运动学实现
  *
  * 约定看头文件 Algo/Inc/mecanum.h：
  *   轮序 0=左前 1=右前 2=左后 3=右后；vx 前为正，vy 左为正，wz 逆时针为正
  * 判卷：bash tools/host_check.sh → Tests/test_app.c + Tests/model_check.py
  * 示例：docs/91-答案示例.md 的「mecanum.c」一节（或 git show main:Algo/Src/mecanum.c）
  ******************************************************************************
  */
#include "mecanum.h"

void mecanum_inverse(const chassis_geom_t *g, chassis_vel_t v, wheel_speed_t *out)
{
    /* 伪代码：
     *   局部变量: float k, r;
     *   (1) 若 g 为空 或 out 为空 -> return
     *   (2) r = g->wheel_radius
     *       若 r <= 0 -> out->w[0..3] 全写 0，return（防除零）
     *   (3) k = g->half_wheelbase + g->half_track
     *   (4) 四个轮子（0 左前 / 1 右前 / 2 左后 / 3 右后）:
     *           out->w[0] = (v.vx - v.vy - k*v.wz) / r
     *           out->w[1] = (v.vx + v.vy + k*v.wz) / r
     *           out->w[2] = (v.vx + v.vy - k*v.wz) / r
     *           out->w[3] = (v.vx - v.vy + k*v.wz) / r
     *
     *   建议先自己推一遍再对 (4)：想「vx 向前 / vy 向左 / wz 逆时针」时每个轮子被
     *   带着往哪转，符号自己定；推完再回来看这四行。
     */
    (void)g;
    (void)v;
    if (out != 0)
    {
        out->w[0] = 0.0f;
        out->w[1] = 0.0f;
        out->w[2] = 0.0f;
        out->w[3] = 0.0f;
    }
}

void mecanum_forward(const chassis_geom_t *g, wheel_speed_t w, chassis_vel_t *out)
{
    /* 伪代码：
     *   局部变量: float r, k;
     *   (1) 若 g 为空 或 out 为空 -> return
     *   (2) r = g->wheel_radius;   k = g->half_wheelbase + g->half_track
     *       若 r <= 0 或 k <= 0 -> out 的 vx / vy / wz 全写 0，return
     *   (3) out->vx = r * 0.25f * ( w0 + w1 + w2 + w3 )
     *       out->vy = r * 0.25f * (-w0 + w1 + w2 - w3 )
     *       out->wz = (r / (4.0f * k)) * (-w0 + w1 - w2 + w3 )
     *   判卷：model_check.py 要求「逆 → 正」往返误差 < 1e-9
     */
    (void)g;
    (void)w;
    if (out != 0)
    {
        out->vx = 0.0f;
        out->vy = 0.0f;
        out->wz = 0.0f;
    }
}

float mecanum_limit(wheel_speed_t *out, float max_radps)
{
    /* 伪代码：
     *   局部变量: float peak = 0.0f, scale = 1.0f;  uint8_t i;
     *   (1) 若 out 为空 或 max_radps <= 0 -> return 1.0f
     *   (2) 遍历 i = 0..3: a = w[i] 的绝对值；若 a > peak 则 peak = a
     *   (3) 若 peak > max_radps:
     *           scale = max_radps / peak
     *           四轮都乘 scale（用同一个 scale，只缩大小不改方向）
     *   (4) return scale（没超速就是 1.0）
     */
    (void)out;
    (void)max_radps;
    return 1.0f;
}
