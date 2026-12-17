# AT8236

单路电机驱动。片上四片 AT8236-MS（6.5–40 V，持续 2 A，峰值 3.6 A），对应 M1–M4。

## 接线（本板）

| 通道 | PWM（IN1） | 方向（IN2） |
|---|---|---|
| M1 | PA6 / TIM3_CH1 | PC0 |
| M2 | PA7 / TIM3_CH2 | PC1 |
| M3 | PB0 / TIM3_CH3 | PC2 |
| M4 | PB1 / TIM3_CH4 | PC3 |

## 用法

```cpp
#include "motor/at8236/at8236.hpp"

ec::At8236 motor[4] = {
  {&htim3, TIM_CHANNEL_1, GPIOC, GPIO_PIN_0},
  {&htim3, TIM_CHANNEL_2, GPIOC, GPIO_PIN_1},
  {&htim3, TIM_CHANNEL_3, GPIOC, GPIO_PIN_2},
  {&htim3, TIM_CHANNEL_4, GPIOC, GPIO_PIN_3},
};

void motor_init() {
  for (auto & m : motor) m.start();
}

void motor_test() {
  motor[0].set(0.25f, true);   // 25% 正转
  motor[1].set(0.25f, false);  // 25% 反转（轮子悬空再试）
}
```

## 要点

- **PWM 频率**在 CubeMX 里配 TIM3：按 20 kHz 设（72 MHz / 3600 ≈ 20 kHz），避开人耳啸叫；
  `set()` 里读的是 `ARR`，改频率不用改代码。
- **方向脚**：`forward && !reverse_dir` → 低电平。装车后第一件事是把四轮悬空、给 10% 占空比逐个确认转向，
  转向反了就把该路 `reverse_dir` 置 `true`（或者调电机线），**不要**靠上层取反来凑——轮序和方向必须是 Bsp 的事。
- **没有电流采样**：ISEN 直接接地、VREF = 3.3 V，软件看不见电流。MG310 堵转 2.0 A 正好顶在芯片持续上限，
  所以上层的功率限制 / 堵转检测只能靠「编码器无反馈 + 占空比高」间接判断，不能读电流。
- 急停/故障时调用 `stop()` 清占空比；`stop()` 不关 PWM 通道，`start()` 只需上电调用一次。
