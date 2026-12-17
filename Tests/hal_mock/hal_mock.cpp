#include "gpio.h"
#include "tim.h"
#include "uart.h"

#include <cstring>

uint8_t mock_uart_last_tx[32];
uint16_t mock_uart_last_len = 0u;
int mock_uart_fail = 0;

static uint32_t s_tick = 0u;

extern "C" {

void HAL_GPIO_WritePin(GPIO_TypeDef * port, uint16_t pin, GPIO_PinState state)
{
  if (port == nullptr) {
    return;
  }
  if (state == GPIO_PIN_SET) {
    port->ODR |= (uint32_t)pin;
  } else {
    port->ODR &= ~(uint32_t)pin;
  }
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef * port, uint16_t pin)
{
  if (port == nullptr) {
    return GPIO_PIN_RESET;
  }
  return ((port->ODR & (uint32_t)pin) != 0u) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef * htim, uint32_t channel)
{
  if (htim == nullptr || htim->Instance == nullptr || channel >= 4u) {
    return HAL_ERROR;
  }
  htim->Instance->pwm_on_mask |= (1u << channel);
  return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_PWM_Stop(TIM_HandleTypeDef * htim, uint32_t channel)
{
  if (htim == nullptr || htim->Instance == nullptr || channel >= 4u) {
    return HAL_ERROR;
  }
  htim->Instance->pwm_on_mask &= ~(1u << channel);
  return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Encoder_Start(TIM_HandleTypeDef * htim, uint32_t channel)
{
  (void)channel;
  if (htim == nullptr || htim->Instance == nullptr) {
    return HAL_ERROR;
  }
  htim->Instance->encoder_on = 1u;
  return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Transmit(
  UART_HandleTypeDef * huart, const uint8_t * data, uint16_t len, uint32_t timeout)
{
  (void)huart;
  (void)timeout;
  if (mock_uart_fail != 0 || data == nullptr || len > sizeof(mock_uart_last_tx)) {
    return HAL_TIMEOUT;
  }
  std::memcpy(mock_uart_last_tx, data, len);
  mock_uart_last_len = len;
  return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
  return s_tick;
}

void mock_tick_set(uint32_t ms)
{
  s_tick = ms;
}

void mock_uart_reset(void)
{
  std::memset(mock_uart_last_tx, 0, sizeof(mock_uart_last_tx));
  mock_uart_last_len = 0u;
}

void mock_uart_force_fail(int fail)
{
  mock_uart_fail = fail;
}

}  // extern "C"
