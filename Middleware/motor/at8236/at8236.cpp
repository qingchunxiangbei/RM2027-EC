#include "motor/at8236/at8236.hpp"

namespace ec
{

At8236::At8236(
  TIM_HandleTypeDef * htim, uint32_t channel, GPIO_TypeDef * dir_port, uint16_t dir_pin,
  bool reverse_dir)
: htim_(htim),
  channel_(channel),
  dir_port_(dir_port),
  dir_pin_(dir_pin),
  reverse_dir_(reverse_dir),
  duty_(0.0f)
{
}

void At8236::start()
{
  __HAL_TIM_SET_COMPARE(htim_, channel_, 0u);
  HAL_TIM_PWM_Start(htim_, channel_);
}

void At8236::set(float duty, bool forward)
{
  if (duty < 0.0f) {
    duty = 0.0f;
  }
  if (duty > 1.0f) {
    duty = 1.0f;
  }
  duty_ = duty;

  // 正转 e.g. forward=true, reverse_dir=false → 方向脚拉低
  const bool dir_high = (!forward) != reverse_dir_;
  HAL_GPIO_WritePin(dir_port_, dir_pin_, dir_high ? GPIO_PIN_SET : GPIO_PIN_RESET);

  const uint32_t arr = htim_->Instance->ARR;
  const uint32_t ccr = (uint32_t)(duty * (float)(arr + 1u) + 0.5f);
  __HAL_TIM_SET_COMPARE(htim_, channel_, ccr);
}

void At8236::stop()
{
  duty_ = 0.0f;
  __HAL_TIM_SET_COMPARE(htim_, channel_, 0u);
}

}  // namespace ec
