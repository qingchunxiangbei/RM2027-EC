#ifndef BSP_MOTOR_H
#define BSP_MOTOR_H

#include <stdint.h>

/* 四路电机输出：ch 0..3 对应板上 M1..M4
 *
 * 为什么是 duty + dir 而不是带符号的 PWM：
 *   M1-M4（ESOP-8）到底是「单 PWM + 方向脚」还是「双 PWM(IN1/IN2)」尚未确认
 *   （第 7 脚是 ILIM 还是 ISEN 也没定）。用这个签名两种接法都能实现：
 *     单 PWM：dir 控制方向脚，PWM 出 duty
 *     双 PWM：dir 决定哪一路出 PWM，另一路给低
 *   硬件最终定了，只改 bsp_motor.c，上层零改动。
 */

#define BSP_MOTOR_NUM 4

typedef enum {
    BSP_MOTOR_DIR_REV = 0,   /* 反转 */
    BSP_MOTOR_DIR_FWD = 1    /* 正转 */
} bsp_motor_dir_t;

/* 定时器 PWM 起振，四路初始占空比 0。上电必须调用，且在使能电机电源之前。 */
void bsp_motor_init(void);

/* 设置单路输出。
 * ch   : 0..3
 * duty : 0.0f .. 1.0f，超出范围按边界截断（不返回错误）
 * 返回 : 0 成功；-1 ch 越界；-2 未初始化
 */
int bsp_motor_set(int ch, float duty, bsp_motor_dir_t dir);

/* 四路同时关断（duty=0）。急停与故障状态必须调用。 */
void bsp_motor_stop_all(void);

#endif /* BSP_MOTOR_H */
