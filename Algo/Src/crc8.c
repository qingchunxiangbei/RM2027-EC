/**
  ******************************************************************************
  * @file    crc8.c
  * @brief   CRC-8 实现
  ******************************************************************************
  */
#include "crc8.h"

#define CRC8_POLY  0x31u
#define CRC8_INIT  0xFFu

uint8_t crc8_calc(const uint8_t *data, uint16_t len)
{
    uint8_t  crc = CRC8_INIT;
    uint16_t i;
    uint8_t  bit;

    if (data == 0)
    {
        return crc;
    }

    for (i = 0u; i < len; i++)
    {
        crc ^= data[i];
        for (bit = 0u; bit < 8u; bit++)
        {
            if ((crc & 0x80u) != 0u)
            {
                crc = (uint8_t)(((uint32_t)crc << 1) ^ CRC8_POLY);
            }
            else
            {
                crc = (uint8_t)(crc << 1);
            }
        }
    }

    return crc;
}

uint8_t crc8_verify(const uint8_t *frame, uint16_t len)
{
    if ((frame == 0) || (len < 2u))
    {
        return 0u;
    }

    return (crc8_calc(frame, (uint16_t)(len - 1u)) == frame[len - 1u]) ? 1u : 0u;
}
