#include "io/servo/servo.hpp"

namespace ec
{

Servo::Servo(TIM_HandleTypeDef * htim, uint32_t channel, float clock_hz, float max_angle)
: htim_(htim), channel_(channel), clock_hz_(clock_hz), max_angle_(max_angle)
{
}

void Servo::start()
{
  HAL_TIM_PWM_Start(htim_, channel_);
}

void Servo::stop()
{
  HAL_TIM_PWM_Stop(htim_, channel_);
}

void Servo::set(float angle)
{
  if (angle < 0.0f) {
    angle = 0.0f;
  }
  if (angle > max_angle_) {
    angle = max_angle_;
  }

  // 1 MHz 计数：ARR = 20000 得到 50 Hz 周期，500~2500 个 tick 对应 500~2500 us
  const float psc_div = clock_hz_ / 1e6f;
  const uint32_t psc = (uint32_t)(psc_div - 1.0f + 0.5f);
  __HAL_TIM_SET_PRESCALER(htim_, psc);
  __HAL_TIM_SET_AUTORELOAD(htim_, 20000u - 1u);

  const float ratio = angle / max_angle_;
  const uint32_t ccr = (uint32_t)(500.0f + ratio * 2000.0f + 0.5f);
  __HAL_TIM_SET_COMPARE(htim_, channel_, ccr);
}

}  // namespace ec
