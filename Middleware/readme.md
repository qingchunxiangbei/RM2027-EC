# Middleware · RM2027 电控中间件

面向本队板子（STM32F303RBT6 + AT8236 ×4 + MG310 + BMI055 + MS200）的薄封装层。
组织方式参考同济 SuperPower 的 `sp_middleware`（命名空间 + 四大类 + 构造注入 HAL 句柄），
**代码全部按本板原理图重写**；同济原版只作为参考克隆在
`Reference/cloned_tongji_sp_middleware/`（命名空间 `sp::`），供对照学习，不参与本工程编译；
该目录**只在本机保留，不入库**（`.gitignore` 已忽略）。

- 命名空间：`ec::`
- 头文件包含方式：把本目录加进 include 路径，然后 `#include "io/servo/servo.hpp"`
- 只依赖 CubeMX 生成的 HAL 头（`tim.h` / `gpio.h` / `uart.h`），不依赖任何操作系统、不动 `Algo/`

## 四大类（对应 sp_middleware 的划分）

| 目录 | 装什么 | 本仓库现在有什么 |
|---|---|---|
| `io/` | 单片机与板外设之间的交互：舵机、激光笔、蜂鸣器、上位机链路 | `servo` `laser` `buzzer` `vision` |
| `motor/` | 电机与编码器相关 | `at8236`（四路驱动） `encoder`（四路编码器） |
| `referee/` | 裁判系统相关 | **暂缺**：校内赛没有裁判系统硬件，原理图也没留裁判串口 |
| `tools/` | 机器人控制常用的工具算法 | `crc16` `heartbeat` `topic` |

> `tools/` 里**没有** PID / 麦轮 / 云台自稳 / 状态机——这些已经在 `Algo/` 里（纯 C、主机上能跑测试），
> 中间件不重复造。`Algo/crc8.c` 与这里的 `crc16` 是两套不同用途的校验，各管各的协议。

## 本板引脚映射（来自 2026-12-11 原理图评审，逐脚核过）

| 功能 | 类 | 外设 | 引脚 | 备注 |
|---|---|---|---|---|
| 电机 1–4 PWM | `ec::At8236` | TIM3 CH1–CH4 | PA6 / PA7 / PB0 / PB1 | 接 IN1 |
| 电机 1–4 方向 | `ec::At8236` | GPIO 推挽 | PC0 / PC1 / PC2 / PC3 | 接 IN2 |
| 编码器 1 | `ec::Encoder` | TIM1 CH1/CH2 | PA8 / PA9 | PH1 |
| 编码器 2 | `ec::Encoder` | TIM2 CH1/CH2 | PA0 / PA1 | PH2（TIM2 是 32 位） |
| 编码器 3 | `ec::Encoder` | TIM8 CH1/CH2 | PC6 / PC7 | PH3 |
| 编码器 4 | `ec::Encoder` | TIM4 CH1/CH2 | PB6 / PB7 | PH4 |
| 舵机 1 / 2 | `ec::Servo` | TIM15 CH1 / CH2 | PA2 / PA3 | H3 / H2，50 Hz |
| 舵机 3 / 4 | `ec::Servo` | TIM16 CH1 / TIM17 CH1 | PB8 / PB9 | H10 / H11，50 Hz |
| 上位机串口 | `ec::VisionLink` | USART3 | PC10 / PC11 | **不是 USART1**；接口 U44 |
| 激光笔 | `ec::Laser` | GPIO | PC13 | 经 1 kΩ 到 S8050 基极 |
| 蜂鸣器 | `ec::Buzzer` | GPIO | PB12 | 高电平触发（按实物确认） |

**已知未做**：IMU（BMI055，SPI1 + PC8，待按 datasheet 写寄存器驱动）、灯串（PB2，驱动方式待定）、
CAN（板上只留了扩展，没有收发器）、裁判系统（见 `referee/readme.md`）。

## 怎么接进 CubeMX 工程

CubeMX 生成的是 C 工程。中间件是 C++，两种做法任选：

**CMake 工程（CubeMX 6.x 默认）** —— 在 `CMakeLists.txt` 里加：

```cmake
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Middleware/io/servo/servo.cpp
    Middleware/io/laser/laser.cpp
    Middleware/io/buzzer/buzzer.cpp
    Middleware/io/vision/vision.cpp
    Middleware/motor/at8236/at8236.cpp
    Middleware/motor/encoder/encoder.cpp
    Middleware/tools/crc16/crc16.cpp
)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE Middleware)
```

**Keil / CubeIDE** —— 把 `Middleware` 整个目录加进工程，包含路径加上 `Middleware`，C++ 源文件照常编译。

**调用点**（`Core/Src/main.c` 的 `USER CODE` 区，C 文件里调 C++ 要包一层）：

```cpp
extern "C" {
#include "io/servo/servo.hpp"   // 不能直接放在 .c 里，见下
}
```

更稳的做法是新建 `App/Src/mw_glue.cpp`，在里面 `new` 或全局构造中间件对象，
再暴露 `extern "C"` 的 C 接口给 `main.c` 调。原因：中间件对象有构造函数（要传 `&htim3`、`&huart3`），
C 的 `main.c` 没法直接构造 C++ 类。

## 典型用法（四路电机 + 编码器 + 串口）

```cpp
#include "motor/at8236/at8236.hpp"
#include "motor/encoder/encoder.hpp"
#include "io/vision/vision.hpp"

// 电机：PWM 通道 + 方向脚，一一对应
ec::At8236 motor[4] = {
  {&htim3, TIM_CHANNEL_1, GPIOC, GPIO_PIN_0},
  {&htim3, TIM_CHANNEL_2, GPIOC, GPIO_PIN_1},
  {&htim3, TIM_CHANNEL_3, GPIOC, GPIO_PIN_2},
  {&htim3, TIM_CHANNEL_4, GPIOC, GPIO_PIN_3},
};

// 编码器：轮子一圈的计数 = 线数 × 4 × 减速比，例如 MG310 500 线 × 4 × 20 = 40000
ec::Encoder enc[4] = {
  {&htim1, 40000.0f}, {&htim2, 40000.0f}, {&htim8, 40000.0f}, {&htim4, 40000.0f},
};

ec::VisionLink link(&huart3);

void setup() {
  for (auto & m : motor) m.start();
  for (auto & e : enc) e.start();
}

void tick_1ms() {
  float w = enc[0].update(0.001f);   // rad/s
  motor[0].set(0.3f, true);          // 30% 正转
}
```

## 模块清单

| 模块 | 路径 | 说明 |
|---|---|---|
| Servo | `io/servo/` | 50 Hz PWM 舵机，角度 → 500–2500 µs |
| Laser | `io/laser/` | 激光笔开关（PC13 → S8050） |
| Buzzer | `io/buzzer/` | 蜂鸣器开关（PB12） |
| Vision | `io/vision/` | 上下位机 18 字节固定帧，流式解析 + CRC16 |
| At8236 | `motor/at8236/` | 单路 AT8236：PWM 占空比 + 方向脚 |
| Encoder | `motor/encoder/` | 定时器编码器模式：增量、累计、角速度 |
| CRC16 | `tools/crc16/` | CRC-16/CCITT-FALSE（poly 0x1021, init 0xFFFF） |
| Heartbeat | `tools/heartbeat/` | 心跳守护：任务/链路定期 `feed()`，超时由 `poll()` 回调一次进安全状态 |
| Topic | `tools/topic/` | 类型安全的话题（发布/订阅，只留最新一份）：模块之间不互相 include（头文件模板，无 .cpp） |

## 主机侧校验（不需要板子、不需要 ARM 编译器）

```bash
sh tools/mw_check.sh
```

用 `Tests/hal_mock/` 里的 HAL 桩编译中间件全部 `.cpp` 并跑 8 组检查：
CRC 标准向量、舵机限位与 CCR、AT8236 占空比与方向、编码器 16 位回绕、激光/蜂鸣器电平、视觉帧收发与错帧拒绝、心跳守护边界与掉线回调、话题发布/订阅与退订复用。
