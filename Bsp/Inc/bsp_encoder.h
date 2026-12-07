#ifndef BSP_ENCODER_H
#define BSP_ENCODER_H

#include <stdint.h>

/* 四路编码器测速，ch 0..3 与 bsp_motor 的通道号一一对应
 * （同一路 ch 必须指同一个轮子，这是轮序的唯一真相）
 */

#define BSP_ENCODER_NUM 4
#define BSP_ENCODER_CPR 0        /* 待填：编码器线数 × 4（四倍频） */

/* 四路定时器编码器模式初始化。 */
void bsp_encoder_init(void);

/* 读某轮转速。
 * 返回 : rad/s，带符号（正 = 车前进方向该轮的转向），已做减速比换算
 * 注意 : 函数名沿用历史命名，单位是 rad/s 不是 rpm —— 以本注释为准
 */
float bsp_encoder_get_rpm(int ch);

/* 读累计脉冲数（用于里程/打滑判断），带符号。 */
int32_t bsp_encoder_get_count(int ch);

/* 清零累计脉冲。标定前调用。 */
void bsp_encoder_reset(void);

#endif /* BSP_ENCODER_H */
