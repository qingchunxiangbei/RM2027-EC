# CRC16

CRC-16/CCITT-FALSE（poly `0x1021`，init `0xFFFF`，不反射、不异或）。

- 视觉链路的 18 字节帧用它（见 `io/vision`）。
- 与 `Algo/crc8.c` 的 CRC-8（poly 0x31）不是同一个东西：一个管上位机串口帧，一个管下位机内部/调试帧，别混用。

## 用法

```cpp
#include "tools/crc16/crc16.hpp"

uint16_t c = ec::crc16(buf, 16);   // 16 字节数据 → CRC
bool ok = ec::verify_crc16(frame, 18);  // frame 末尾 2 字节是 CRC 小端
```

标准向量（主机测试里核对）：ASCII `"123456789"` → `0x29B1`。
