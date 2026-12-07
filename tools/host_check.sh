#!/bin/sh
# 主机侧一键校验：语法告警 + 逻辑联调 + 算法模型
# 不需要板子、不需要交叉编译器、不需要 CubeMX。
#   用法：sh tools/host_check.sh
set -e
cd "$(dirname "$0")/.."

CC=${CC:-gcc}
INC="-IAlgo/Inc -IBsp/Inc -IApp/Inc -ITests"
# 故意开得比板子上还严：主机上放过的告警，上板就是 bug
FLAGS="-std=c11 -Wall -Wextra -Wshadow -Wconversion -Wsign-conversion -Wstrict-prototypes"

mkdir -p build_host

echo "== 1/3 编译（严格告警，零容忍）"
$CC $FLAGS $INC -o build_host/test_app Algo/Src/*.c App/Src/app_task.c \
    Tests/bsp_stub.c Tests/test_app.c -lm

echo "== 2/3 应用层逻辑联调"
./build_host/test_app

echo "== 3/3 算法等价模型"
python Tests/model_check.py

echo ""
echo "全部通过。注意：这只证明逻辑对，不证明电机转。"
