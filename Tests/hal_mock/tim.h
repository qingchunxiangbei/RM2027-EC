#ifndef HAL_MOCK_TIM_H
#define HAL_MOCK_TIM_H

#include "hal_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  uint32_t ARR;
  uint32_t PSC;
  uint32_t CNT;
  uint32_t CCR[4];
  uint32_t pwm_on_mask;  // bit0..3 = CH1..CH4
  uint32_t encoder_on;
} TIM_TypeDef;

typedef struct
{
  TIM_TypeDef * Instance;
} TIM_HandleTypeDef;

#define TIM_CHANNEL_1 0u
#define TIM_CHANNEL_2 1u
#define TIM_CHANNEL_3 2u
#define TIM_CHANNEL_4 3u
#define TIM_CHANNEL_ALL 0xFFFFFFFFu

#define __HAL_TIM_SET_PRESCALER(h, v) ((h)->Instance->PSC = (uint32_t)(v))
#define __HAL_TIM_SET_AUTORELOAD(h, v) ((h)->Instance->ARR = (uint32_t)(v))
#define __HAL_TIM_SET_COMPARE(h, ch, v) ((h)->Instance->CCR[(ch)] = (uint32_t)(v))
#define __HAL_TIM_GET_COUNTER(h) ((h)->Instance->CNT)
#define __HAL_TIM_SET_COUNTER(h, v) ((h)->Instance->CNT = (uint32_t)(v))

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef * htim, uint32_t channel);
HAL_StatusTypeDef HAL_TIM_PWM_Stop(TIM_HandleTypeDef * htim, uint32_t channel);
HAL_StatusTypeDef HAL_TIM_Encoder_Start(TIM_HandleTypeDef * htim, uint32_t channel);

#ifdef __cplusplus
}
#endif

#endif  // HAL_MOCK_TIM_H
