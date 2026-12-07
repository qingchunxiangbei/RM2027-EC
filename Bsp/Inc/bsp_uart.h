#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>

/* 串口：一个给调试打印，一个给上位机/图传（如果板上有第二路）。
 * 调试串口建议只发文本，二进制协议走 CAN 或另一个口。
 */

typedef void (*bsp_uart_rx_cb_t)(const uint8_t *data, uint16_t len);

/* 初始化。baud 常用 115200 / 460800 / 921600。 */
int bsp_uart_init(uint32_t baud);

/* 阻塞发送，超时返回已发送字节数。 */
int bsp_uart_write(const uint8_t *data, uint16_t len);

/* 注册接收回调，逐字节回调（协议解析在 App 里做，或用环形缓冲自己取）。 */
void bsp_uart_on_rx(bsp_uart_rx_cb_t cb);

/* 非阻塞取一个字节，无数据返回 -1。 */
int bsp_uart_read_byte(void);

/* 调试用：printf 风格输出（内部用 vsnprintf，不要在高频任务里调用）。 */
int bsp_uart_printf(const char *fmt, ...);

#endif /* BSP_UART_H */
