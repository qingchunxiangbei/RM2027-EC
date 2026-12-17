#include "io/vision/vision.hpp"

#include <cstring>

#include "tools/crc16/crc16.hpp"

namespace ec
{

static_assert(sizeof(VisionToGimbal) == VISION_FRAME_LEN, "VisionToGimbal 必须是 18 字节");
static_assert(sizeof(GimbalToVision) == VISION_FRAME_LEN, "GimbalToVision 必须是 18 字节");

VisionLink::VisionLink(UART_HandleTypeDef * huart)
: huart_(huart), rx_(), buf_(), idx_(0u), rx_frames_(0u), rx_errors_(0u), last_rx_ms_(0u),
  has_frame_(false)
{
  std::memset(&rx_, 0, sizeof(rx_));
  std::memset(buf_, 0, sizeof(buf_));
}

int VisionLink::send(uint8_t mode, uint8_t state, float yaw_deg, float pitch_deg, float chassis_yaw_deg)
{
  GimbalToVision tx;
  tx.head[0] = VISION_HEAD_0;
  tx.head[1] = VISION_HEAD_1;
  tx.mode = mode;
  tx.state = state;
  tx.yaw = yaw_deg;
  tx.pitch = pitch_deg;
  tx.chassis_yaw = chassis_yaw_deg;
  tx.crc16 = crc16(reinterpret_cast<const uint8_t *>(&tx), (uint32_t)(VISION_FRAME_LEN - 2u));

  // 拷到非 const 缓冲区再发：兼容旧版 HAL 的 uint8_t* 形参
  uint8_t frame[VISION_FRAME_LEN];
  std::memcpy(frame, &tx, VISION_FRAME_LEN);
  const HAL_StatusTypeDef st = HAL_UART_Transmit(huart_, frame, (uint16_t)VISION_FRAME_LEN, 10u);
  return (st == HAL_OK) ? 0 : -1;
}

bool VisionLink::feed(uint8_t byte)
{
  if (idx_ == 0u) {
    if (byte == VISION_HEAD_0) {
      buf_[0] = byte;
      idx_ = 1u;
    }
    return false;
  }
  if (idx_ == 1u) {
    if (byte == VISION_HEAD_1) {
      buf_[1] = byte;
      idx_ = 2u;
    } else if (byte == VISION_HEAD_0) {
      idx_ = 1u;  // 连续 0xA5：后一个当帧头
    } else {
      idx_ = 0u;
    }
    return false;
  }

  buf_[idx_] = byte;
  ++idx_;
  if (idx_ < VISION_FRAME_LEN) {
    return false;
  }

  idx_ = 0u;
  if (!verify_crc16(buf_, VISION_FRAME_LEN)) {
    ++rx_errors_;
    return false;
  }

  std::memcpy(&rx_, buf_, VISION_FRAME_LEN);
  ++rx_frames_;
  last_rx_ms_ = HAL_GetTick();
  has_frame_ = true;
  return true;
}

bool VisionLink::connected(uint32_t timeout_ms) const
{
  if (!has_frame_) {
    return false;
  }
  return (uint32_t)(HAL_GetTick() - last_rx_ms_) <= timeout_ms;
}

}  // namespace ec
