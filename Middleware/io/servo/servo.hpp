#ifndef EC__SERVO_HPP
#define EC__SERVO_HPP

#include "tim.h"

namespace ec
{

// 50 Hz 舵机（SG90 / MG996R 一类）：角度 → 500–2500 us 线性映射
class Servo
{
public:
  // htim     : 定时器句柄，例如 &htim15
  // channel  : 通道，例如 TIM_CHANNEL_1
  // clock_hz : 预分频前的定时器计数时钟，单位 Hz。F303 主频 72 MHz 时 TIM15/16/17 传 72e6f
  // max_angle: 舵机最大角度（度），按实物填 180.0f 或 270.0f
  Servo(TIM_HandleTypeDef * htim, uint32_t channel, float clock_hz, float max_angle);

  // 起振该通道 PWM（先 start 再 set；不 start 只改 CCR 不会出波）
  void start();

  // 停该通道 PWM，舵机断力矩（上电自检失败 / 急停时用）
  void stop();

  // 设置角度 [0, max_angle]，越界自动夹到端点。单位：度
  void set(float angle);

  float max_angle() const { return max_angle_; }

private:
  TIM_HandleTypeDef * htim_;
  uint32_t channel_;
  float clock_hz_;
  float max_angle_;
};

}  // namespace ec

#endif  // EC__SERVO_HPP
