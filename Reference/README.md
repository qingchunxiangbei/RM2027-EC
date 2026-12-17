# Reference · 学习参考资料

> ⚠️ **这个目录里放的是「克隆来的」别人的代码，不是本队写的，也不参与本仓库编译。**
> 单独用 `Middleware/`（我们自己的，命名空间 `ec::`）和本目录（同济的，命名空间 `sp::`）时，别把两边混在一起。

## 目录内容

| 目录 | 是什么 | 来源 | 能不能改 |
|---|---|---|---|
| `cloned_tongji_sp_middleware/` | 同济大学 SuperPower 战队 25 赛季电控中间件（克隆快照） | https://github.com/HDMing6/sp_middleware | 本地随便改；改了会直接显示在 VS Code 源代码管理里，提交前看清改的是参考代码还是我们的 `Middleware/` |

克隆的元数据（仓库地址、commit、克隆日期、许可提醒）写在
`cloned_tongji_sp_middleware/CLONED.md`，那份文件顶部也有同样的来源提示。

## 它长什么样（先看哪）

| 子目录 | 里面有什么 | 值得看什么 |
|---|---|---|
| `io/` | `servo` `vision` `buzzer` `led` `can` `dbus` `adc` `bmi088` `ws2812` `plotter` 等 | 舵机 / 视觉链路 / 蜂鸣器的接口怎么划；每个模块一份 `readme.md` 的写法 |
| `motor/` | `rm_motor` `lk_motor` `dm_motor` `ddt_motor` `super_cap` 等 | 电机类怎么封速度环/位置环、怎么接 GM6020/M3508/达妙等不同电机 |
| `referee/` | `vt02` `vt03` `ui` `pm02` `referee_protocol` | 裁判系统协议、UI 元素管理；校内赛没有裁判硬件，只当资料看 |
| `tools/` | `crc` `pid` `fuzzy_pid` `low_pass_filter` `mahony` `mecanum` `swerve` `diff_drive` `motor_composer` `math_tools` `yaw_feedward` 等 | PID、麦轮/全向/舵轮的运动分解、Mahony 姿态解算、CRC 算法 |

## 和我们 `Middleware/` 的区别

- 我们的是 `ec::`，按本板原理图引脚和 AT8236/MG310/MS200 写的，**能编译进本板工程**；
- 这里是同济的 `sp::`，面向他们自己的 C 板（`cboard.ioc` / `dmboard.ioc`），**引脚、电机型号、控制链路都和我们的板子不一样**，不能直接替换；
- 这里只作对照学习：接口风格、模块划分、readme 组织方式，以及以后要做自瞄/功率控制/裁判系统时可翻的参考实现。

## 许可与分发提醒

- 上游仓库**没有 LICENSE 文件**，按版权默认规则不能随便重新分发；目前只放在队内仓库里当学习参考。
- 如果以后要把本仓库公开到 GitHub，**先删掉 `cloned_tongji_sp_middleware/`（或取得上游作者许可）再公开**，别把别人的代码一起推出去。
- 上游有用代码被引用进我们自己的模块时，在文件头写清「思路参考自 sp_middleware 的 xxx」，别整段照抄。
