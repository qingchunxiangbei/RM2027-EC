#include "tools/crc16/crc16.hpp"

namespace ec
{

uint16_t crc16(const uint8_t * data, uint32_t len)
{
  uint16_t crc = 0xFFFFu;
  for (uint32_t i = 0u; i < len; ++i) {
    crc ^= (uint16_t)((uint16_t)data[i] << 8);
    for (int b = 0; b < 8; ++b) {
      if ((crc & 0x8000u) != 0u) {
        crc = (uint16_t)((uint16_t)(crc << 1) ^ 0x1021u);
      } else {
        crc = (uint16_t)(crc << 1);
      }
    }
  }
  return crc;
}

bool verify_crc16(const uint8_t * data, uint32_t len_with_crc)
{
  if (len_with_crc < 3u) {
    return false;
  }
  const uint32_t crc_pos = len_with_crc - 2u;
  const uint16_t expect =
    (uint16_t)((uint16_t)data[crc_pos] | (uint16_t)((uint16_t)data[crc_pos + 1u] << 8));
  return crc16(data, crc_pos) == expect;
}

}  // namespace ec
