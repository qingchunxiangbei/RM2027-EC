# Heartbeat（心跳守护）

给「每隔一段时间就该有动静」的任务/链路各挂一个闹钟：按时 `feed()` 就没事，
超过时限没喂就由 `poll()` 触发一次回调，用来进安全状态（停电机、关激光、退出视觉接管、关蜂鸣器等）。

思路参考跃鹿 `basic_framework` 的 `modules/daemon`，但这里**时间 `now_ms` 由调用方传入**，
所以不 include 任何 HAL 头，PC 上能直接跑单元测试（同 `Algo` 层的规矩：时间不自己取）。

## 用法

```cpp
#include "tools/heartbeat/heartbeat.hpp"
#include "io/vision/vision.hpp"

ec::Heartbeat hb;
ec::VisionLink link(&huart3);

// 回调只置标志；App 主循环看到后退出视觉接管、关激光（进什么安全状态由 App 决定）
static volatile bool g_vision_lost = false;
static void on_vision_lost(int id, void * ctx) {
  (void)id;
  (void)ctx;
  g_vision_lost = true;
}

void setup() {
  // 注册：超时 200 ms；now_ms 是注册时刻（从此刻起计时，第一次也必须按时喂）
  hb_vision = hb.add(200u, HAL_GetTick(), on_vision_lost, nullptr);
}

// 串口收帧处：每收到一帧合法指令就喂一次
if (link.feed(byte)) {
  hb.feed(hb_vision, HAL_GetTick());
}

// 100 Hz / 1 kHz 周期任务里：轮询并查看状态
hb.poll(HAL_GetTick());
if (!hb.alive(hb_vision, HAL_GetTick())) {
  // 视觉已掉线（最多等一次 poll 就会触发上面回调）
}
```

同一套还可以监视别的对象，例如：

- 主循环心跳：`hb.add(50u, now, on_main_lost)`，主循环自己每圈 `feed()`，超时说明程序卡死（回调里尽量只置标志）；
- 遥控链路：`hb.add(500u, now, on_rc_lost)`，收到遥控帧就 `feed()`；
- 任务看门狗：A 任务只能证明自己活着时，才去喂 B 任务的狗。

## 语义（背下来就不踩坑）

| 操作 | 行为 |
|---|---|
| `add(timeout_ms, now_ms, cb, ctx)` | 成功返回 `0..7`；`timeout_ms == 0` 或表满返回 `-1`。从 `now_ms` 起计时，**第一次也必须按时 `feed()`** |
| `feed(id, now_ms)` | 重新计时并解除掉线状态；返回 `false` 表示句柄无效（已 `remove` 或从未成功 `add`） |
| `alive(id, now_ms)` | `now - last_feed <= timeout_ms` 才算活着（**等于时限仍算活着**，`>` 才超时） |
| `poll(now_ms)` | 只对「已超时且还没报过」的对象触发回调，返回本次新触发个数；**重新 `feed()` 前不会重复回调** |
| `timeouts(id)` | 累计掉线次数（每次回调记 1），重新 `feed()` 后保留 |
| `remove(id)` | 摘掉对象，句柄立刻失效；返回值表示是否摘成功 |

- 时间差用无符号减法计算，`HAL_GetTick()` 跨过 32 位回绕（约 49.7 天）也不会误报。
- `ctx` 可以放任何你想在回调里找到的对象指针（如 `&link`、状态机指针）；没有就传 `nullptr`。
- 回调在 `poll()` 里同步执行，**要短**：置标志、关输出即可，别在里面发串口、跑几十毫秒的延时。
- 全静态存储（`MAX_WATCHERS = 8`），无 `new`、无 STL、无虚函数，可直接放全局区。

## 和其他模块的关系

- 它**不主动做事**，只是「谁掉线了就告诉你」；掉线后进什么安全状态由 `App` 层决定（例如 `Algo/robot_fsm` 切回空闲模式、电机给 0）。
- `VisionLink::connected(200ms)` 依然是链路自己的判活；两者不冲突：`connected()` 用来看「现在能不能用视觉数据」，
  `Heartbeat` 用来「掉线那一刻通知一次，去关激光/切模式」。可以只选一个，也可以把 `connected()` 的结果喂给 `Heartbeat`。
- `Tools` 不重复造 `Algo/` 里已有的东西：PID、麦轮、云台自解算还在 `Algo/`，这里只管调度层面的存活判断。
