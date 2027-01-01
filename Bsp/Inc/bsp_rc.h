#ifndef BSP_RC_H
#define BSP_RC_H

#include <stdint.h>

/* 遥控输入（DBUS / 串口透传，具体协议由实现方决定）。
 *
 * 【v1 口径】主板 v1 的遥控链路改走 NF-04 2.4G：bsp_nf04.h 收原始字节
 *   → proto.c 解 16 B 帧 → App 取摇杆/按键/急停。本文件作备胎保留
 *   （H1 有线 DBUS / 串口透传），D07 接 App 时统一改旧调用。
 *
 * 这一层只回答「摇杆在什么位置」，不回答「车该跑多快」——
 * 后者是应用层的决定。所以这里返回归一化量，不返回 m/s，
 * 也不 include 任何 Algo 的头文件（否则 Bsp → Algo 反向依赖，分层就破了）。
 */

/* 协议解析初始化（含串口或 DBUS 定时器）。 */
void bsp_rc_init(void);

/* 取摇杆归一化轴值。
 * x : 左右，−1.0（左）.. +1.0（右）
 * y : 前后，−1.0（后）.. +1.0（前）
 * w : 旋转，−1.0（顺时针）.. +1.0（逆时针）
 * 返回: 0 成功；-1 指针为空；-2 无有效帧（超过 500 ms 没收到）
 */
int bsp_rc_get_axes(float *x, float *y, float *w);

/* 拨杆/按键状态，按位给出，含义由使用方定义。 */
uint16_t bsp_rc_get_switches(void);

/* 急停是否触发（0/1）。硬件急停与遥控急停任一为真都算。 */
int bsp_rc_estop_active(void);

/* 最后一帧的接收时刻（HAL_GetTick 的毫秒值），用于判超时。 */
uint32_t bsp_rc_last_rx_ms(void);

#endif /* BSP_RC_H */
