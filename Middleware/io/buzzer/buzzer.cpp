#include "io/buzzer/buzzer.hpp"

namespace ec
{

Buzzer::Buzzer(GPIO_TypeDef * port, uint16_t pin, bool active_high)
: port_(port), pin_(pin), active_high_(active_high), on_(false)
{
  off();
}

void Buzzer::on()
{
  set(true);
}

void Buzzer::off()
{
  set(false);
}

void Buzzer::set(bool enable)
{
  on_ = enable;
  const bool level_high = (enable == active_high_);
  HAL_GPIO_WritePin(port_, pin_, level_high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

}  // namespace ec
