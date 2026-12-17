# Vision（上位机串口链路）

树莓派 ↔ STM32 的固定 18 字节帧。**先把这个协议两边定死，再各自写代码**——
视觉同学按它发，电控按它收；谁改了字段先说话。

## 物理层

- 本板：USART3，`PC10 = TX`、`PC11 = RX`（CubeMX 里配 USART3 AF7，**不是 USART1**）
- 3.3 V TTL，8N1，无流控
- 初始波特率 115200；确认无丢帧后可升 460800
- 建议 udev 固定树莓派侧串口号（`/dev/ttyACM*` 会变）

## 帧格式（两个方向都是 18 字节，小端）

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0 | 1 | head0 | `0xA5` |
| 1 | 1 | head1 | `0x5A` |
| 2 | 1 | mode | 见下 |
| 3 | 1 | fire / state | 下行：`fire` 0/1；上行：`state` 0 正常 / 1 急停 / 2 故障 |
| 4 | 4 | float #1 | 下行 `yaw`（目标期望 yaw，度）；上行 `yaw`（云台当前 yaw，度） |
| 8 | 4 | float #2 | 下行 `pitch`（度）；上行 `pitch`（度） |
| 12 | 4 | float #3 | 下行 `distance`（m，无效 `-1.0f`）；上行 `chassis_yaw`（底盘航向，度） |
| 16 | 2 | crc16 | CRC-16/CCITT-FALSE，覆盖字节 0..15，小端 |

**下行 mode（视觉→电控）**：0 空闲 / 1 跟随（视觉接管云台）/ 2 打靶（选靶 + 允许开激光）
**上行 mode（电控→视觉）**：0 空闲 / 1 手动 / 2 视觉接管 / 3 急停或故障

约定：`fire = 1` 只有 `mode = 2` 时电控才会开激光；其它组合一律关。

## 用法

```cpp
#include "io/vision/vision.hpp"

ec::VisionLink link(&huart3);

// 串口接收：把收到的字节逐个丢进来（例如在 HAL_UART_RxCpltCallback 里）
void on_uart_rx(uint8_t b) {
  if (link.feed(b)) {
    // 一整帧校验通过：link.mode() / link.fire() / link.yaw() / link.pitch() / link.distance()
  }
}

// 20 ms 周期发回云台状态
void gimbal_report() {
  link.send(/*mode=*/2, /*state=*/0, /*yaw=*/90.0f, /*pitch=*/0.0f, /*chassis_yaw=*/0.0f);
}

// 判掉线：超过 200 ms 没收到合法帧
if (!link.connected(200)) { /* 视觉失联：退出视觉接管，激光关 */ }
```

## 要点

- **流式解析**：`feed()` 自己找帧头、等满 18 字节、验 CRC；不用先攒一整包再丢。
  一帧中间出现 `0xA5 0x5A` 也不怕，固定长度 + CRC 会把坏帧拒掉（`rx_errors()` 会加）。
- **半包**：`feed()` 返回 `false` 不代表出错，只是还没收齐。错帧才计入 `rx_errors()`。
- `send()` 是阻塞发送（超时 10 ms）。1 kHz 任务里不要调——放 20 ms 或 100 ms 周期任务里发。
- 线上发 **float 的原样内存**（小端）：STM32F303 与树莓派都是小端，`struct.pack('<2sBBfffH')` 对得上。
- 还没用 DMA；等链路稳定、要收得更密再改成 DMA + 空闲中断，接口不变。
- 假上位机：`Tests/test_middleware.cpp` 里有组帧/收帧的参考实现，Python 侧照偏移拼即可。
