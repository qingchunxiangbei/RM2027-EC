# Servo

50 Hz 舵机角度输出。只算「角度 → CCR」，不读编码器、不做闭环。

## 接线（本板）

| 舵机口 | 定时器通道 | 引脚 |
|---|---|---|
| H3 | TIM15_CH1 | PA2 |
| H2 | TIM15_CH2 | PA3 |
| H10 | TIM16_CH1 | PB8 |
| H11 | TIM17_CH1 | PB9 |

## 用法

```cpp
#include "io/servo/servo.hpp"

ec::Servo yaw(&htim15, TIM_CHANNEL_1, 72e6f, 180.0f);    // 舵机1：180 度
ec::Servo pitch(&htim15, TIM_CHANNEL_2, 72e6f, 180.0f);  // 舵机2

void servo_init() {
    yaw.start();
    pitch.start();
    yaw.set(90.0f);      // 中位
    pitch.set(90.0f);
}
```

## 要点

- `clock_hz` 是**预分频前**的计数时钟：F303 系统 72 MHz 时 APB1 定时器也是 72 MHz（72e6f）。
- 脉宽范围写死 500–2500 µs：MG996R 这类数字舵机一般能给到 2500，SG90 通常 500–2400——
  先把 `set(0)` / `set(max_angle)` 空载各试一次，听有没有顶齿、看臂有没有超程，再决定软件限位。
- 上电未 `start()` 时舵机无力矩，可能被负载带偏；急停或自检失败调 `stop()` 让它松掉，**不要**靠 `set()` 硬扛。
- 四个舵机共用 5V_2 这一路，同时抖动会拉低电压，自检时一只一只动。
