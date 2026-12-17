#ifndef EC__AT8236_HPP
#define EC__AT8236_HPP

#include "gpio.h"
#include "tim.h"

namespace ec
{

// 单路 AT8236 H 桥驱动：IN1 接定时器 PWM，IN2 接方向 GPIO
// 本板四路：PWM = TIM3_CH1..4（PA6/PA7/PB0/PB1），方向 = PC0..PC3
// 注意：ISEN 直接接地、VREF = 3.3 V，板上没有电流采样，本类也没有电流反馈接口
class At8236
{
public:
  // htim/channel : PWM 输出通道
  // dir_port/pin : 方向脚（IN2）
  // reverse_dir  : 如果该路电机安装方向与「前进」相反，置 true 翻转方向脚电平
  At8236(
    TIM_HandleTypeDef * htim, uint32_t channel, GPIO_TypeDef * dir_port, uint16_t dir_pin,
    bool reverse_dir = false);

  // PWM 起振，占空比清零
  void start();

  // duty    : [0, 1]，越界自动夹紧
  // forward : true = 车前进方向；false = 反转
  // 方向脚电平：forward 且未反装 → 低；反转 → 高（实测轮子方向不对时改 reverse_dir）
  void set(float duty, bool forward);

  // 占空比清零（不关 PWM，下次 set 直接回来）
  void stop();

  float duty() const { return duty_; }

private:
  TIM_HandleTypeDef * htim_;
  uint32_t channel_;
  GPIO_TypeDef * dir_port_;
  uint16_t dir_pin_;
  bool reverse_dir_;
  float duty_;
};

}  // namespace ec

#endif  // EC__AT8236_HPP
