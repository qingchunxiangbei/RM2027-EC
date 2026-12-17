#ifndef EC__LASER_HPP
#define EC__LASER_HPP

#include "gpio.h"

namespace ec
{

// 激光笔开关：PC13 经 1 kΩ 电阻接 S8050 基极，高电平导通
class Laser
{
public:
  // active_high: 输出高电平时激光开。若实物相反（或换了 NPN/PNP）传 false
  Laser(GPIO_TypeDef * port, uint16_t pin, bool active_high = true);

  void on();
  void off();
  void set(bool enable);
  bool is_on() const { return on_; }

private:
  GPIO_TypeDef * port_;
  uint16_t pin_;
  bool active_high_;
  bool on_;
};

}  // namespace ec

#endif  // EC__LASER_HPP
