#ifndef EC__CRC16_HPP
#define EC__CRC16_HPP

#include <cstdint>

namespace ec
{

// CRC-16/CCITT-FALSE：poly 0x1021，init 0xFFFF，不反射输入/输出，结果不异或
// 标准校验：对 ASCII "123456789" 计算结果为 0x29B1

// len 不含 CRC 本身。返回 16 位校验值
uint16_t crc16(const uint8_t * data, uint32_t len);

// len 含末尾 2 字节 CRC（小端）。通过返回 true
bool verify_crc16(const uint8_t * data, uint32_t len_with_crc);

}  // namespace ec

#endif  // EC__CRC16_HPP
