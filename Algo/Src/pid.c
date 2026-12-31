/**
  ******************************************************************************
  * @file    pid.c
  * @brief   【伪代码 · 你来改】PID 实现（位置式 + 抗积分饱和 + 微分先行）
  *
  * 这个分支上 5 个文件都是同一种格式：
  *   函数体 = 一段中文伪代码（写在注释里） + 占位返回（让编译先过）。
  *   你的事   = 把伪代码逐行翻成 C 语句，把占位的 (void) / return 0 换掉。
  *
  * 怎么用：
  *   1) 字段 / 函数的含义 → 头文件 Algo/Inc/pid.h
  *   2) 判卷 → bash tools/host_check.sh（现在 4 过 6 挂；写到 10 过 0 挂）
  *   3) 示例（写好的成品）→ docs/91-答案示例.md 的「pid.c」一节，
  *      或 git show main:Algo/Src/pid.c
  *   4) 卡住 15 分钟再翻示例；翻了也要自己敲、自己跑绿
  ******************************************************************************
  */
#include "pid.h"

void pid_init(pid_t *p, float kp, float ki, float kd,
              float out_min, float out_max, float i_limit)
{
    /* 伪代码（下面每个字段名都能在 pid.h 里找到）：
     *   (1) 若 p 为空 -> return
     *   (2) p->kp = kp;   p->ki = ki;   p->kd = kd;
     *   (3) p->out_min = out_min;   p->out_max = out_max;
     *   (4) 若 i_limit <= 0（调用方没给积分限幅）:
     *           m = out_max 与 -out_min 里更大的那个
     *           i_limit = (m > 0) ? m : 1.0f
     *   (5) p->integral_min = -i_limit;   p->integral_max = +i_limit;
     *   (6) 清内部状态: p->integral = 0;  p->prev_measured = 0;
     *                   p->out = 0;       p->inited = 0u;
     */
    (void)p;
    (void)kp;
    (void)ki;
    (void)kd;
    (void)out_min;
    (void)out_max;
    (void)i_limit;
}

void pid_reset(pid_t *p)
{
    /* 伪代码：
     *   (1) 若 p 为空 -> return
     *   (2) 只清「内部状态」四件：integral / prev_measured / out = 0，inited = 0u
     *       （kp、ki、kd 和各种限幅是参数，不能清）
     */
    (void)p;
}

float pid_update(pid_t *p, float setpoint, float measured, float dt)
{
    /* 伪代码：
     *   局部变量: float error, derivative = 0.0f, out;
     *   (1) 若 p 为空 或 dt <= 0 -> return 0.0f
     *   (2) error = setpoint - measured
     *   (3) 积分（先累加，再限幅——顺序反了积分会多溢出窗口一帧）:
     *           p->integral = p->integral + error * dt
     *           p->integral = 夹在 [p->integral_min, p->integral_max]
     *   (4) 微分先行（对 measured 求导，不是对 error）:
     *           若 p->inited != 0:
     *               derivative = -(measured - p->prev_measured) / dt
     *           否则（第一帧没历史值）:
     *               p->inited = 1u         // 这一帧微分项保持 0，防尖峰
     *           p->prev_measured = measured
     *   (5) out = p->kp*error + p->ki*p->integral + p->kd*derivative
     *       out = 夹在 [p->out_min, p->out_max]
     *   (6) p->out = out;   return out;
     *
     *   小提示：
     *     - 「夹在 [lo, hi]」= 小于 lo 取 lo、大于 hi 取 hi、否则原值。
     *       可以自己在文件开头写个 static float clampf(float v, float lo, float hi)
     *       （示例就是这种写法）；也可以每处直接写两句 if。
     *     - 判卷看 test_app [2]（推杆后输出 > 2%）和 [5]（死区）。
     */
    (void)p;
    (void)setpoint;
    (void)measured;
    (void)dt;
    return 0.0f;
}
