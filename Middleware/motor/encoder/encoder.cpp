#include "motor/encoder/encoder.hpp"

namespace ec
{

namespace
{
constexpr float kTwoPi = 6.28318530718f;
}  // namespace

Encoder::Encoder(TIM_HandleTypeDef * htim, float counts_per_rev)
: htim_(htim),
  counts_per_rev_(counts_per_rev),
  last_(0u),
  delta_(0),
  total_(0),
  radps_(0.0f)
{
}

void Encoder::start()
{
  reset();
  HAL_TIM_Encoder_Start(htim_, TIM_CHANNEL_ALL);
}

void Encoder::reset()
{
  __HAL_TIM_SET_COUNTER(htim_, 0u);
  last_ = 0u;
  delta_ = 0;
  total_ = 0;
  radps_ = 0.0f;
}

float Encoder::update(float dt_s)
{
  // 低 16 位取差：16 位定时器直接回绕；32 位 TIM2 只要单周期增量 < 32768 也成立
  // （1 kHz 采样、23 万计数/s 时增量约 230，余量足够）
  const uint16_t now = (uint16_t)__HAL_TIM_GET_COUNTER(htim_);
  const uint16_t raw = (uint16_t)(now - last_);
  const int16_t d = (raw < 0x8000u) ? (int16_t)raw : (int16_t)((int32_t)raw - 65536);

  last_ = now;
  delta_ = (int32_t)d;
  total_ += delta_;

  if (dt_s > 0.0f) {
    radps_ = (float)delta_ * kTwoPi / counts_per_rev_ / dt_s;
  } else {
    radps_ = 0.0f;
  }
  return radps_;
}

}  // namespace ec
