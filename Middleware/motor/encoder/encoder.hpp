#ifndef EC__ENCODER_HPP
#define EC__ENCODER_HPP

#include "tim.h"

namespace ec
{

// 定时器编码器模式读取：增量、累计、角速度
// 本板四路各占一个定时器：TIM1(PA8/PA9)、TIM2(PA0/PA1)、TIM8(PC6/PC7)、TIM4(PB6/PB7)
class Encoder
{
public:
  // htim          : 已配成编码器模式的定时器句柄
  // counts_per_rev: 轮子转一圈的计数（线数 × 4 × 减速比）
  //                 MG310 500 线 × 4 × 20 = 40000
  Encoder(TIM_HandleTypeDef * htim, float counts_per_rev);

  // 计数清零并启动编码器计数
  void start();

  // 计数清零（标定前调用）
  void reset();

  // 每个控制周期调用一次：读计数值，更新增量、累计与角速度
  // dt_s : 距上次调用的秒数，必须 > 0
  // 返回 : 本次测得的轮转速，单位 rad/s，带符号（正负由 A/B 相序与安装方向决定）
  float update(float dt_s);

  float radps() const { return radps_; }
  int32_t delta() const { return delta_; }
  int32_t total() const { return total_; }

private:
  TIM_HandleTypeDef * htim_;
  float counts_per_rev_;
  uint16_t last_;
  int32_t delta_;
  int32_t total_;
  float radps_;
};

}  // namespace ec

#endif  // EC__ENCODER_HPP
