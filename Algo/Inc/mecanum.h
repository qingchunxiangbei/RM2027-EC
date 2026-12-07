/**
  ******************************************************************************
  * @file    mecanum.h
  * @brief   麦轮底盘运动学：车体速度 <-> 四轮转速
  *
  * 约定（改硬件时务必先核对，符号错了表现为"想往前冲却斜着跑"）：
  *   - 轮序固定为 0=左前, 1=右前, 2=左后, 3=右后
  *   - X 型布局，辊子方向朝向车体几何中心
  *   - vx 向前为正，vy 向左为正，wz 逆时针为正
  *   - 轮速单位 rad/s，vx/vy 单位 m/s，wz 单位 rad/s
  ******************************************************************************
  */
#ifndef MECANUM_H
#define MECANUM_H

#include <stdint.h>

typedef struct
{
    float half_wheelbase;   /* 前后轮中心距的一半 (m)，记作 a */
    float half_track;       /* 左右轮中心距的一半 (m)，记作 b */
    float wheel_radius;     /* 轮子半径 (m) */
} chassis_geom_t;

typedef struct
{
    float vx;   /* m/s，向前为正 */
    float vy;   /* m/s，向左为正 */
    float wz;   /* rad/s，逆时针为正 */
} chassis_vel_t;

typedef struct
{
    float w[4]; /* rad/s，顺序：左前、右前、左后、右后 */
} wheel_speed_t;

/**
  * @brief  逆运动学：车体速度 -> 四轮目标转速（底盘速度环的设定值来源）
  */
void mecanum_inverse(const chassis_geom_t *g, chassis_vel_t v, wheel_speed_t *out);

/**
  * @brief  正运动学：四轮实际转速 -> 车体速度（用于里程计估计）
  */
void mecanum_forward(const chassis_geom_t *g, wheel_speed_t w, chassis_vel_t *out);

/**
  * @brief  等比例限幅：任何一个轮子超速时，四个轮子同时缩放
  * @param  out       待处理的目标转速
  * @param  max_radps 单个轮子的允许上限
  * @retval 缩放系数（1.0 表示未缩放）
  *
  * 为什么必须等比例缩放：
  *   如果只把超速的那个轮子砍到上限，另外三个不变，
  *   合成出来的运动方向就变了，车会往意料之外的方向漂。
  *   等比例缩放只降低速度大小，不改变方向。
  */
float mecanum_limit(wheel_speed_t *out, float max_radps);

#endif /* MECANUM_H */
