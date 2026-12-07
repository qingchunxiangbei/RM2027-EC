/**
  ******************************************************************************
  * @file    crc8.h
  * @brief   CRC-8 校验（多项式 0x31，初值 0xFF）
  *
  * 通信链路上只要有一帧数据被干扰却仍被当成合法指令执行，
  * 后果就是"车自己突然动一下"。所以每一帧都必须带校验。
  ******************************************************************************
  */
#ifndef CRC8_H
#define CRC8_H

#include <stdint.h>

/**
  * @brief  计算一段数据的 CRC-8
  * @param  data 数据首地址
  * @param  len  字节数
  * @retval 校验值
  */
uint8_t crc8_calc(const uint8_t *data, uint16_t len);

/**
  * @brief  校验一帧：把除最后一字节外的内容算 CRC，与最后一字节比较
  * @retval 1 = 通过，0 = 失败
  */
uint8_t crc8_verify(const uint8_t *frame, uint16_t len);

#endif /* CRC8_H */
