#ifndef BSP_SERVO_H
#define BSP_SERVO_H

#include <stdint.h>

/* 舵机输出：直接把 CCR 写进定时器，不做角度换算。
 * 角度 → 脉宽 → CCR 的换算在 Algo/gimbal.c 里做（那是数学，不是硬件）。
 */

#define BSP_SERVO_NUM 2

/* 定时器起振：1 MHz 计数，50 Hz 周期（ARR = 20000-1）。 */
void bsp_servo_init(void);

/* 写比较值。
 * ch  : 0 = yaw，1 = pitch
 * ccr : 1 MHz 计数下的计数值，对应 500..2500 us 即 500..2500
 * 返回: 0 成功；-1 ch 越界；-2 未初始化
 */
int bsp_servo_set_ccr(int ch, uint32_t ccr);

/* 全部回到中位（1500 us）。上电与急停时调用。 */
void bsp_servo_center(void);

#endif /* BSP_SERVO_H */
