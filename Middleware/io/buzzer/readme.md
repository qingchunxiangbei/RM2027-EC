# Buzzer

蜂鸣器开关（PB12）。

```cpp
#include "io/buzzer/buzzer.hpp"

ec::Buzzer buzzer(GPIOB, GPIO_PIN_12);

buzzer.on();
buzzer.off();
```

## 要点

- `on()/off()` 是**电平**开关，适合板上有源蜂鸣器（给电就响）。
- 如果实物是**无源**蜂鸣器（直流只「嗒」一声），需要 2–4 kHz 方波才能发声：
  这时别用这个类，改用定时器 PWM 通道（或软件翻转），确认原理图上 PB12 是否接在可用定时器通道。
- 上电自检时短响一声（比如 100 ms）是好习惯：能确认蜂鸣器与供电正常，答辩演示也听得见。
