#ifndef HAL_MOCK_GPIO_H
#define HAL_MOCK_GPIO_H

#include "hal_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  uint32_t ODR;
} GPIO_TypeDef;

typedef enum
{
  GPIO_PIN_RESET = 0,
  GPIO_PIN_SET = 1
} GPIO_PinState;

void HAL_GPIO_WritePin(GPIO_TypeDef * port, uint16_t pin, GPIO_PinState state);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef * port, uint16_t pin);

#ifdef __cplusplus
}
#endif

#endif  // HAL_MOCK_GPIO_H
