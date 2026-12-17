#ifndef EC__BUZZER_HPP
#define EC__BUZZER_HPP

#include "gpio.h"

namespace ec
{

// 蜂鸣器开关：PB12 驱动（高电平响，按实物确认有源/无源）
class Buzzer
{
public:
  Buzzer(GPIO_TypeDef * port, uint16_t pin, bool active_high = true);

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

#endif  // EC__BUZZER_HPP
