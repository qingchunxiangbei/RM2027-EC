#ifndef BSP_IMU_H
#define BSP_IMU_H

#include <stdint.h>

/* 总线：SPI1（PB3/4/5，CS=PA6，INT=PC12/PC15），器件 BMI055。
 * 引脚以 docs/08-硬件速查_主板与整车.md 为准，D11 实现时按网表再核。
 */

/* 姿态解算结果，单位统一为「度」。
 * yaw 必须连续：不因跨越 ±180° 而跳变（解缠在驱动内部做完，
 * 上层拿到的 yaw 可以直接相减做误差）。
 */

/* 初始化总线、配置量程、做零偏校准（校准期间车必须静止）。
 * 返回 : 0 成功；-1 通信失败；-2 校准失败（车在动）
 */
int bsp_imu_init(void);

/* 读欧拉角。
 * yaw   : 连续航向角，可超出 ±180°，正 = 逆时针（右手系）
 * pitch : 俯仰角，−90 .. +90，正 = 抬头
 * 返回  : 0 成功；-1 数据未就绪；-2 指针为空
 */
int bsp_imu_get_euler(float *yaw, float *pitch);

/* 读 yaw 角速度（rad/s），用于判断「是否在被推着转」。 */
int bsp_imu_get_yaw_rate(float *radps);

#endif /* BSP_IMU_H */
