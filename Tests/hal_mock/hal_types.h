#ifndef HAL_MOCK_TYPES_H
#define HAL_MOCK_TYPES_H

// 主机侧校验用的 HAL 桩：只声明中间件用到的那点类型与函数，
// 让 g++ 不拿 STM32 HAL 也能编译草稿逻辑。真编译（Keil/CMake）走 CubeMX 的 HAL。

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
  HAL_OK = 0,
  HAL_ERROR = 1,
  HAL_BUSY = 2,
  HAL_TIMEOUT = 3
} HAL_StatusTypeDef;

#ifdef __cplusplus
}
#endif

#endif  // HAL_MOCK_TYPES_H
