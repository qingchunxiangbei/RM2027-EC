#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdint.h>

/* 【v1 不用】新方案没有 CAN 设备：遥控走 NF-04（SPI2）、雷达/相机挂树莓派
 *   （UART U44）。本接口和已通过的 mw_check 保持不动，留作备胎。
 *
 * bxCAN（F4 系列自带控制器）+ 板上收发器（U57，HVSON-8 3*3）
 *
 * 波特率是对端设备定的，所以做成参数而不是宏 —— 对端定了之后
 * 只在 app_init() 里改一个数，不动驱动代码。
 *
 * 三个必须知道的点：
 *   1. bxCAN 的帧里没有「帧头」也没有「长度字节」：长度由 DLC 位给出，
 *      ID 是硬件过滤器匹配的，不是靠软件扫字符串。所以「丢帧」八成是
 *      过滤器配错了，不是协议解析错了。
 *   2. 收发器有 STB（standby）脚，拉错电平就永远收不到 —— 而且
 *      回环模式照样通过，因为回环不走物理层。这是最容易骗过自己的一种「成功」。
 *   3. 终端电阻：总线两端各 120 Ω，量 CAN_H 与 CAN_L 之间应是约 60 Ω。
 */

#define BSP_CAN_MAX_DLC 8

typedef void (*bsp_can_rx_cb_t)(uint32_t id, const uint8_t *data, uint8_t len);

/* 初始化。baud 例：500000 / 1000000。
 * 返回: 0 成功；-1 波特率无法由当前时钟分频得到（这个必须报错，不能猜）；
 *       -2 进入初始化模式超时（通常是没接时钟或收发器供电问题）
 */
int bsp_can_init(uint32_t baud);

/* 标准帧发送（11 位 ID）。邮箱满时返回 -3，调用方决定重试还是丢弃。 */
int bsp_can_send(uint32_t id, const uint8_t *data, uint8_t len);

/* 注册接收回调。回调在中断上下文执行，里面不许打印、不许延时。 */
void bsp_can_on_rx(bsp_can_rx_cb_t cb);

/* 回环模式开关：只验证软件链路（邮箱、过滤器、中断），不验证收发器。 */
void bsp_can_set_loopback(int enable);

#endif /* BSP_CAN_H */
