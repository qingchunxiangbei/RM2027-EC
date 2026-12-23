#!/bin/sh
# 主机侧中间件校验：用 Tests/hal_mock 的 HAL 桩编译并跑 8 组检查。
# 不需要板子、不需要 ARM 编译器、不需要 CubeMX。
#   用法：sh tools/mw_check.sh
set -e
cd "$(dirname "$0")/.."

CXX=${CXX:-g++}
FLAGS="-std=c++11 -Wall -Wextra -Wshadow -Wconversion -Wsign-conversion"

mkdir -p build_host

echo "== 编译中间件（严格告警，零容忍）"
$CXX $FLAGS -IMiddleware -ITests/hal_mock \
    -o build_host/test_middleware \
    Middleware/io/servo/servo.cpp \
    Middleware/io/laser/laser.cpp \
    Middleware/io/buzzer/buzzer.cpp \
    Middleware/io/vision/vision.cpp \
    Middleware/motor/at8236/at8236.cpp \
    Middleware/motor/encoder/encoder.cpp \
    Middleware/tools/crc16/crc16.cpp \
    Middleware/tools/heartbeat/heartbeat.cpp \
    Tests/hal_mock/hal_mock.cpp \
    Tests/test_middleware.cpp

echo "== 跑检查"
./build_host/test_middleware

echo ""
echo "中间件全部通过。注意：这只证明封装逻辑对，不证明板子上电机转。"
