#ifndef EC__VISION_HPP
#define EC__VISION_HPP

#include <cstdint>

#include "uart.h"

namespace ec
{

constexpr uint8_t VISION_HEAD_0 = 0xA5u;
constexpr uint8_t VISION_HEAD_1 = 0x5Au;
constexpr uint32_t VISION_FRAME_LEN = 18u;

// 上下位机串口帧：固定 18 字节，小端；float 是 IEEE754 单精度；CRC16 覆盖前 16 字节
// 波特率建议 115200（报文很稀疏，每帧 18 字节约 1.6 ms）或 460800
#pragma pack(push, 1)

// 上位机（树莓派）→ 下位机（电控）
struct VisionToGimbal
{
  uint8_t head[2];  // 0xA5 0x5A
  uint8_t mode;     // 0 空闲; 1 跟随（视觉接管云台）; 2 打靶（视觉选靶，允许开激光）
  uint8_t fire;     // 0 关激光; 1 开激光（仅 mode=2 有效）
  float yaw;        // 目标期望 yaw，单位：度（世界系）
  float pitch;      // 目标期望 pitch，单位：度（世界系）
  float distance;   // 解算出的目标距离，单位：m；无效填 -1.0f
  uint16_t crc16;   // CRC-16/CCITT-FALSE，小端
};

// 下位机（电控）→ 上位机（树莓派）
struct GimbalToVision
{
  uint8_t head[2];   // 0xA5 0x5A
  uint8_t mode;      // 云台当前模式：0 空闲; 1 手动; 2 视觉接管; 3 急停/故障
  uint8_t state;     // 0 正常; 1 急停; 2 故障
  float yaw;         // 云台当前 yaw，单位：度
  float pitch;       // 云台当前 pitch，单位：度
  float chassis_yaw; // 底盘航向，单位：度（给视觉做云台规划/目标运动建模）
  uint16_t crc16;    // 同上
};

#pragma pack(pop)

// 上位机链路：发送一帧 + 流式接收解析
class VisionLink
{
public:
  explicit VisionLink(UART_HandleTypeDef * huart);

  // 下位机 -> 上位机：组帧并阻塞发送（超时 10 ms）。返回 0 成功，-1 失败
  int send(uint8_t mode, uint8_t state, float yaw_deg, float pitch_deg, float chassis_yaw_deg);

  // 逐字节喂入（主循环轮询或串口接收回调里都能调）。
  // 收满 18 字节且 CRC 正确返回 true，同时更新下面的指令字段；错帧返回 false 并计数
  bool feed(uint8_t byte);

  // 最近一帧合法指令是否在 timeout_ms 内（基于 HAL_GetTick）
  bool connected(uint32_t timeout_ms = 200u) const;

  // 最近一帧合法指令（feed 返回过 true 才有意义）
  uint8_t mode() const { return rx_.mode; }
  bool fire() const { return rx_.fire != 0u; }
  float yaw() const { return rx_.yaw; }
  float pitch() const { return rx_.pitch; }
  float distance() const { return rx_.distance; }

  // 统计：合法帧数 / 错帧数，用于串口调试打印
  uint32_t rx_frames() const { return rx_frames_; }
  uint32_t rx_errors() const { return rx_errors_; }

private:
  UART_HandleTypeDef * huart_;
  VisionToGimbal rx_;
  uint8_t buf_[VISION_FRAME_LEN];
  uint32_t idx_;
  uint32_t rx_frames_;
  uint32_t rx_errors_;
  uint32_t last_rx_ms_;
  bool has_frame_;
};

}  // namespace ec

#endif  // EC__VISION_HPP
