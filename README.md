# RM2027-EC · 电控组主仓库

校内赛机器人的电控代码仓库。**一个队一个仓库，每人一条分支**，评审按每个人名下的 commit 记录打分。

> 结构不是随便分的：`Algo` 纯数学、`Bsp` 只碰寄存器、`App` 只做决策。
> 这样四个人能同时改四个地方而不互相踩脚——冲突不是靠小心避免的，是靠分层避免的。

## 当前状态

| 部分 | 状态 | 说明 |
|---|---|---|
| `Algo/` | 可用 | 5 个模块，模型校验 32 项 + 应用层联调 10 项全过 |
| `Bsp/` | **只有接口声明** | 等板子到手才能写真实现，`.h` 里的函数签名是四个人分工的依据 |
| `Middleware/` | **可用（C++）** | 面向 HAL 的薄封装：AT8236 电机、编码器、舵机、激光、蜂鸣器、视觉链路 + CRC16 + 心跳守护 + 话题总线；主机侧桩测试 8 组全过 |
| `App/` | 骨架 | 只写了任务调度与状态机的接线，逻辑待填；可调常数集中在 `App/Inc/app_config.h` |
| `Core/` | 未生成 | 由 CubeMX 生成，**只由一个人负责** |

## 目录

```
RM2027-EC/
├─ App/          应用层：模式切换、任务调度、裁判系统逻辑。不碰寄存器，不写数学
├─ Algo/         算法层：PID / 麦轮逆解 / 云台自稳 / 状态机 / CRC8。纯 C，不 include 任何 HAL 头
├─ Bsp/          板级层：电机 PWM、编码器、IMU、串口、CAN。唯一允许出现 HAL 的地方
├─ Middleware/   中间件（C++）：io/motor/tools 三类，构造时注入 HAL 句柄，按本板引脚写（见 Middleware/readme.md）
├─ Core/         CubeMX 生成物（.ioc + main.c + 中断）。只由一人改
├─ Tests/        主机侧校验：不开板也能跑的等价模型与单元测试（hal_mock/ 是中间件的 HAL 桩）
├─ tools/        脚本：commit message 检查、串口小工具
├─ docs/         分层约定 / 接口清单 / 提交规范 / VS Code 使用
├─ Reference/    同济 sp_middleware 参考克隆（非本队原创，不入库，仅本地）
├─ .vscode/      VS Code 工作区配置：校验任务、clangd 参数、推荐扩展
└─ .githooks/    提交前自动检查（启用方式见 docs/03）
```

**依赖方向只有一个：** `App → Algo → Bsp`。反过来就是错的——`Algo` 里如果出现 `#include "stm32f4xx_hal.h"`，说明分层已经破了。

## 怎么跑

```bash
# 主机侧算法校验（不需要板子、不需要交叉编译器）
python Tests/model_check.py

# 主机侧一键校验（C 严格告警编译 + 逻辑联调 + 模型）
bash tools/host_check.sh

# 主机侧中间件校验（用 hal_mock 桩编译中间件全部 .cpp，跑 8 组检查）
bash tools/mw_check.sh

# 检查一条 commit message 合不合规
python tools/check_msg.py "feat(pid): 加积分分离，100rpm 超调从 18% 降到 6%"
```

上板编译在 CubeMX 生成的工程里做（`cmake --build build` 或 Keil），产物不进仓库。

## 在 VS Code 里开发和提交

仓库自带 `.vscode/`（校验任务、clangd 参数、推荐扩展）和 `tools/gen_compile_commands.py`（生成 clangd 用的 `compile_commands.json`），不用自己配：

- **提交到本地仓库**：打开仓库根目录 → 左侧「源代码管理」（`Ctrl+Shift+G`）→ 暂存改动 → 按 `类型(范围): 描述` 写 message → 点 ✓ 提交。message 不合规会被 `commit-msg` 钩子拦下（规则见 `docs/03-提交规范.md`）。
- **跑校验**：`Ctrl+Shift+B` 依次刷新 `compile_commands.json`、跑 `host_check.sh` + `mw_check.sh`；只跑中间件用 `Tasks: Run Test Task`。
- **C/C++ 跳转**：装 clangd 扩展，首次运行 `python tools/gen_compile_commands.py`（默认校验任务也会顺手刷新）。
- **参考代码**：`Reference/cloned_tongji_sp_middleware/` 是从公开仓库克隆的同济 sp_middleware（命名空间 `sp::`，非本队原创、不参与本工程编译）。它**只在本地保留、不入库**（已写进 `.gitignore`）；来源、commit、许可提醒见 `Reference/README.md`。
- 详细步骤（打开、切分支、提交、跑校验）：`docs/04-VSCode使用.md`。

## 我要做什么

1. **第一次进仓库**：读 `docs/01-分层约定.md`，然后按 `docs/03-提交规范.md` 配好 git 身份
2. **认领模块**：在 `docs/02-接口清单.md` 里写下你的名字，一个模块只能有一个人
3. **开分支**：`git switch -c feat/你的拼音-模块`
4. **每天至少一次提交**，message 写清「做了什么 + 结果如何」

## 不做什么

- 不直接往 `main` 推（`main` 只放能编译通过的版本）
- 不改别人的模块接口；要改先在群里说，改完当天通知对方
- 不提交 `build/`、`*.o`、Keil 的 `*DebugConfig*`
- 不用 `git push --force`

## 相关文档

- `docs/01-分层约定.md` — 每一层能写什么、不能写什么
- `docs/02-接口清单.md` — Bsp 对外提供哪些函数，谁负责实现
- `docs/03-提交规范.md` — message 格式、分支命名、冲突处理
- `docs/04-VSCode使用.md` — 在 VS Code 里改代码、跑校验、提交到本地仓库
- `Middleware/readme.md` — 中间件模块清单、本板引脚映射、怎么接进 CubeMX 工程
- `Reference/README.md` — 克隆的同济参考代码说明（来源 / 许可 / 和我们中间件的区别）
