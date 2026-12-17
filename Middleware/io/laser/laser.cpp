#include "io/laser/laser.hpp"

namespace ec
{

Laser::Laser(GPIO_TypeDef * port, uint16_t pin, bool active_high)
: port_(port), pin_(pin), active_high_(active_high), on_(false)
{
  off();
}

void Laser::on()
{
  set(true);
}

void Laser::off()
{
  set(false);
}

void Laser::set(bool enable)
{
  on_ = enable;
  const bool level_high = (enable == active_high_);
  HAL_GPIO_WritePin(port_, pin_, level_high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

}  // namespace ec
