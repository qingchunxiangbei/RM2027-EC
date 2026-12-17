#ifndef HAL_MOCK_UART_H
#define HAL_MOCK_UART_H

#include "hal_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  int id;
} UART_HandleTypeDef;

HAL_StatusTypeDef HAL_UART_Transmit(
  UART_HandleTypeDef * huart, const uint8_t * data, uint16_t len, uint32_t timeout);

uint32_t HAL_GetTick(void);

// 测试钩子
void mock_tick_set(uint32_t ms);
void mock_uart_reset(void);
void mock_uart_force_fail(int fail);

extern uint8_t mock_uart_last_tx[32];
extern uint16_t mock_uart_last_len;
extern int mock_uart_fail;

#ifdef __cplusplus
}
#endif

#endif  // HAL_MOCK_UART_H
