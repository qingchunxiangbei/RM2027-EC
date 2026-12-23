# Topic（类型安全的话题：发布 / 订阅）

给动辄要互相拿数据的模块找个「中转站」：**发布者只管往里放最新数据，订阅者只管来取**，
两边都不需要认识对方，也就不会为了拿一个数而 `#include` 别人的头文件。

这就是跃鹿 `basic_framework/modules/message_center/` 的 `PubRegister / SubRegister / PubPushMessage / SubGetMessage`
的 C++ 版本。区别一句话：**它用字符串找话题 + malloc 链表，我们用模板在编译期把类型钉死、全静态内存**。

## 用法（3 步）

```cpp
#include "tools/topic/topic.hpp"

// ① 定义消息类型 + 话题（全工程一个实例，别在函数里定义局部话题）
struct VisionCmd
{
  uint8_t mode;     // 0 空闲 / 1 跟随 / 2 打靶
  bool fire;
  float yaw;
  float pitch;
  float distance;
};
ec::Topic<VisionCmd> g_topic_vision_cmd;   // 默认 4 个订阅槽，可写 <VisionCmd, 2> 改

// ② 生产者（串口解析 / 胶水层）—— 有新帧就 publish
VisionCmd c;
c.mode = 1u; c.fire = false; c.yaw = 90.0f; c.pitch = 12.0f; c.distance = 2.5f;
g_topic_vision_cmd.publish(c);

// ③ 消费者（某个控制任务）—— 初始化时 subscribe 一次，周期里 read
int g_vision_sub = -1;                       // 初始化里：g_vision_sub = g_topic_vision_cmd.subscribe();

VisionCmd cmd;
if (g_topic_vision_cmd.read(g_vision_sub, cmd)) {
  // 有新数据才进这里；cmd 是最新一份
}
```

## 接口

| 函数 | 作用 | 返回值 |
|---|---|---|
| `subscribe()` | 占一个订阅槽 | 句柄 `0..MAX_SUBS-1`；满了 `-1` |
| `unsubscribe(sub)` | 退订，槽位可被后来的 `subscribe` 复用 | 句柄无效返回 `false` |
| `publish(v)` | 覆盖最新一份，所有订阅者标记为「有新数据」 | 发布序号（从 1 起） |
| `read(sub, out)` | 该订阅者**有未读新数据**时拷出最新一份 | 没新数据返回 `false` 且**不动 `out`** |
| `peek(out)` | 只看不消费（不管哪个订阅者、不管读没读过） | 从未发布过返回 `false` |
| `seq()` | 已发布次数（版本号） | `uint32_t` |
| `subscribers()` | 当前有效订阅者个数 | `int` |

语义要点（主机测试逐条钉住了）：

- **只保留最新**：连发 10 条，读者只拿到第 10 条 —— 对应 YueLu `QUEUE_SIZE = 1`。控制回路要的就是「现在」，不是历史。
- **各读各的**：A 读过不影响 B 也能读到同一份；A 没读之前又发布了新的，A 读到的是新的（旧的被覆盖）。
- **新订阅者**：一订阅就能读到当前最新一份（如果此前发布过）。
- **不分配内存**：话题对象里就 `T latest_` + 两个 `MAX_SUBS` 的数组；可放全局区、可进 `struct`。

## 什么时候别用它

- 要保存历史（比如日志、回放）→ 它不是队列，请自己加 ring buffer。
- 要跨中断安全（在串口中断里 `publish` 一个 20 字节结构、主循环同时在 `read`）→ **不是原子操作**，有撕裂风险。
  做法：中断里只收字节 / 置标志，`publish` 放主循环；或生产者与消费者约定「值小于机器字长」。
- 需要多播顺序、优先级 → 它没有队列顺序保证，只有「最新」。

## 和 YueLu `message_center` 对照

| | 跃鹿 `message_center`（C） | 我们 `ec::Topic`（C++11） |
|---|---|---|
| 话题身份 | 字符串名，运行时遍历链表查 | 变量本身（编译期就绑在同一对象上） |
| 类型/长度安全 | `void*` + `data_len`，不一致在运行时死循环 | 模板 `T`，传错类型编不过 |
| 内存 | `malloc`（发布者/订阅者/每槽数据） | 无堆：成员内数组 |
| 订阅者上限 | 不限（受内存限制） | `MAX_SUBS`，默认 4，满了 `subscribe` 返回 -1 |
| 队列深度 | 宏 `QUEUE_SIZE` | 固定 1（最新覆盖）；要队列可另封 `ec::Ring<T,N>` |
| 多生产者 | 支持 | 都调同一个 `publish` 即可（同一上下文内） |
| 适合 | 纯 C 工程 | 我们的 `Middleware/`、以后的 C++ 应用层 |

## 主机测试

`Tests/test_middleware.cpp` 的 `test_topic()`（`sh tools/mw_check.sh` 第 8 组）覆盖：
未发布时 `peek/read` 返回 false 且不动输出、只留最新、各订阅者独立进度、退订与槽位复用、满表返回 -1。
