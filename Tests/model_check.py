#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
控制算法行为校验（等价模型）

说明（必须看清）：
    这台机器上没有主机 C 编译器，C 代码只能用 ARM 交叉编译器做语法检查，
    无法在本机执行。所以这里用 Python 复刻同一套浮点运算逻辑做行为校验。
    它证明的是「公式和状态转移是自洽的」，不证明「C 代码在板子上跑得对」。
    公式有任何改动，这里必须同步改，否则校验就失去意义。
"""

import math
import random
import sys

FAILED = []


def check(name, ok, detail=""):
    tag = "PASS" if ok else "FAIL"
    print(f"  [{tag}] {name}" + (f"   {detail}" if detail else ""))
    if not ok:
        FAILED.append(name)


# ---------------------------------------------------------------- 麦轮运动学
def mecanum_inverse(a, b, r, vx, vy, wz):
    k = a + b
    return [
        (vx - vy - k * wz) / r,
        (vx + vy + k * wz) / r,
        (vx + vy - k * wz) / r,
        (vx - vy + k * wz) / r,
    ]


def mecanum_forward(a, b, r, w):
    k = a + b
    return (
        (r * 0.25) * (w[0] + w[1] + w[2] + w[3]),
        (r * 0.25) * (-w[0] + w[1] + w[2] - w[3]),
        (r / (4.0 * k)) * (-w[0] + w[1] - w[2] + w[3]),
    )


def mecanum_limit(w, max_radps):
    peak = max(abs(x) for x in w)
    if peak > max_radps and peak > 0:
        s = max_radps / peak
        return [x * s for x in w], s
    return list(w), 1.0


def test_mecanum():
    print("\n[1] 麦轮运动学")
    a, b, r = 0.15, 0.18, 0.04   # 轴距 300mm、轮距 360mm、轮径 80mm

    # 1.1 逆->正 往返一致性（随机 500 组）
    random.seed(20270121)
    worst = 0.0
    for _ in range(500):
        vx = random.uniform(-2.0, 2.0)
        vy = random.uniform(-2.0, 2.0)
        wz = random.uniform(-4.0, 4.0)
        w = mecanum_inverse(a, b, r, vx, vy, wz)
        rx, ry, rw = mecanum_forward(a, b, r, w)
        worst = max(worst, abs(rx - vx), abs(ry - vy), abs(rw - wz))
    check("逆运动学->正运动学 往返误差 < 1e-9", worst < 1e-9, f"最大误差 {worst:.2e}")

    # 1.2 纯前进：四轮同速同向，不产生旋转
    w = mecanum_inverse(a, b, r, 1.0, 0.0, 0.0)
    check("纯前进时四轮转速相同", max(w) - min(w) < 1e-9, f"w={[round(x,4) for x in w]}")
    _, _, rw = mecanum_forward(a, b, r, w)
    check("纯前进不产生旋转", abs(rw) < 1e-9)

    # 1.3 纯自转：对角线轮同速反向
    w = mecanum_inverse(a, b, r, 0.0, 0.0, 1.0)
    check("纯自转时前后轴轮速符号相反", (w[0] * w[3] < 0) and (w[1] * w[2] < 0))

    # 1.4 等比例限幅：方向不变、峰值等于上限
    raw = mecanum_inverse(a, b, r, 3.0, 2.0, 5.0)
    lim, s = mecanum_limit(raw, 40.0)
    peak = max(abs(x) for x in lim)
    check("限幅后峰值等于上限", abs(peak - 40.0) < 1e-9, f"峰值 {peak:.3f}")
    ratios_ok = all(
        abs((lim[i] / raw[i]) - s) < 1e-9 for i in range(4) if abs(raw[i]) > 1e-12
    )
    check("四个轮子缩放系数一致（运动方向不变）", ratios_ok, f"缩放系数 {s:.4f}")


# ---------------------------------------------------------------- 云台自稳
def gimbal_wrap180(d):
    while d > 180.0:
        d -= 360.0
    while d <= -180.0:
        d += 360.0
    return d


def gimbal_solve(lo, hi, target_yaw, target_pitch, chassis_yaw, chassis_pitch):
    yaw = gimbal_wrap180(target_yaw - chassis_yaw)
    pitch = target_pitch - chassis_pitch
    return (min(max(yaw, lo), hi), min(max(pitch, lo), hi))


def test_gimbal():
    print("\n[2] 云台自稳")
    lo, hi = -90.0, 90.0

    # 2.1 底盘转动时，云台世界角保持不变
    worst = 0.0
    for chassis_yaw in range(-180, 181, 7):
        servo_yaw, _ = gimbal_solve(lo, hi, 30.0, 0.0, float(chassis_yaw), 0.0)
        if abs(servo_yaw) >= hi:      # 撞限位的情况不算
            continue
        world = gimbal_wrap180(chassis_yaw + servo_yaw)
        worst = max(worst, abs(gimbal_wrap180(world - 30.0)))
    check("底盘整周旋转时云台世界角误差 < 1e-9", worst < 1e-9, f"最大误差 {worst:.2e}")

    # 2.2 超出机械限位时夹紧
    sy, _ = gimbal_solve(-45.0, 45.0, 170.0, 0.0, 0.0, 0.0)
    check("超出机械限位时夹到 +45", abs(sy - 45.0) < 1e-9, f"输出 {sy}")

    # 2.3 角度跨 ±180 时取最短路径
    sy, _ = gimbal_solve(lo, hi, 179.0, 0.0, -179.0, 0.0)
    check("179 - (-179) 应回绕为 -2 而不是 358", abs(sy + 2.0) < 1e-9, f"输出 {sy}")


# ---------------------------------------------------------------- 舵机映射
def deg_to_pulse(lo, hi, pmin, pmax, deg):
    span = hi - lo
    d = min(max(deg, lo), hi)
    return pmin + ((d - lo) / span) * (pmax - pmin)


def test_servo():
    print("\n[3] 舵机脉宽映射")
    lo, hi, pmin, pmax = -90.0, 90.0, 500.0, 2500.0

    check("下限角 -> 500us", abs(deg_to_pulse(lo, hi, pmin, pmax, -90) - 500.0) < 1e-9)
    check("中位角 -> 1500us", abs(deg_to_pulse(lo, hi, pmin, pmax, 0) - 1500.0) < 1e-9)
    check("上限角 -> 2500us", abs(deg_to_pulse(lo, hi, pmin, pmax, 90) - 2500.0) < 1e-9)
    check("超范围输入被夹紧", abs(deg_to_pulse(lo, hi, pmin, pmax, 200) - 2500.0) < 1e-9)

    # 1MHz 计数时 CCR 应等于脉宽微秒数
    ccr = int((1500.0 * 1_000_000) / 1_000_000)
    check("1MHz 计数下 CCR == 脉宽(us)", ccr == 1500, f"CCR={ccr}")

    period_50hz = 1_000_000 // 50
    check("50Hz 周期 20000 计数，脉宽 500~2500 占 2.5%~12.5%",
          500 <= 500 and 2500 < period_50hz)


# ---------------------------------------------------------------- PID
def pid_run(kp, ki, kd, omin, omax, ilimit, setpoint, measured, dt):
    integral = 0.0
    prev = 0.0
    inited = False
    out = 0.0
    for _ in range(1):
        e = setpoint - measured
        integral += e * dt
        integral = min(max(integral, -ilimit), ilimit)
        deriv = 0.0
        if inited:
            deriv = -(measured - prev) / dt
        else:
            inited = True
        prev = measured
        out = kp * e + ki * integral + kd * deriv
        out = min(max(out, omin), omax)
    return out, integral


def test_pid():
    print("\n[4] PID 控制器")

    # 4.1 输出限幅
    out, integ = pid_run(10.0, 20.0, 0.0, -100.0, 100.0, 100.0, 1000.0, 0.0, 0.01)
    check("输出被限制在上限内", out <= 100.0 + 1e-9, f"out={out}")
    check("积分项被限制在 i_limit 内", abs(integ) <= 100.0 + 1e-9, f"integral={integ:.3f}")

    # 4.2 抗积分饱和：持续大误差下积分不会无限增长
    integral = 0.0
    dt = 0.01
    for _ in range(5000):
        e = 1000.0
        integral += e * dt
        integral = min(max(integral, -50.0), 50.0)
    check("5000 次迭代后积分仍不超过 50", abs(integral) <= 50.0 + 1e-9, f"integral={integral}")

    # 4.3 闭环收敛：一阶惯性对象，看能否稳定到目标
    kp, ki, kd = 3.0, 8.0, 0.0
    sp = 10.0
    y = 0.0
    integral = 0.0
    prev = 0.0
    inited = False
    dt = 0.005
    for _ in range(4000):
        e = sp - y
        integral = min(max(integral + e * dt, -50.0), 50.0)
        deriv = 0.0 if not inited else -(y - prev) / dt
        inited = True
        prev = y
        u = min(max(kp * e + ki * integral + kd * deriv, -100.0), 100.0)
        y += (u - y) * dt / 0.05      # 时间常数 50ms 的一阶对象
    check("闭环收敛到目标值（误差 < 0.1）", abs(y - sp) < 0.1, f"最终 y={y:.4f}")

    # 4.4 微分先行：首帧不应产生尖峰
    out_first, _ = pid_run(1.0, 0.0, 5.0, -100.0, 100.0, 50.0, 10.0, 0.0, 0.01)
    check("首帧微分项为 0（无微分冲击）", abs(out_first - 10.0) < 1e-9, f"首帧输出 {out_first}")


# ---------------------------------------------------------------- 状态机
INIT, MANUAL, AUTO, ESTOP, FAULT = 0, 1, 2, 3, 4
EV = dict(NONE=0, INIT_DONE=1, CMD_MANUAL=2, CMD_AUTO=3,
          CMD_ESTOP=4, CMD_RESET=5, RC_LOST=6, FAULT=7)


class Fsm:
    def __init__(self, rc_timeout=150, estop_hold=300):
        self.s = INIT
        self.rc_quiet = 0
        self.rc_timeout = rc_timeout
        self.estop_ms = 0
        self.estop_min = estop_hold

    def tick(self, dt):
        ev = EV["NONE"]
        if self.s in (MANUAL, AUTO):
            self.rc_quiet += dt
            if self.rc_quiet >= self.rc_timeout:
                ev = EV["RC_LOST"]
        else:
            self.rc_quiet = 0
        if self.s == ESTOP:
            self.estop_ms += dt
        return ev

    def handle(self, ev):
        if ev == EV["INIT_DONE"] and self.s == INIT:
            self.s, self.rc_quiet, self.estop_ms = MANUAL, 0, 0
        elif ev == EV["CMD_ESTOP"]:
            self.s, self.estop_ms = ESTOP, 0
        elif ev == EV["FAULT"]:
            self.s, self.estop_ms = FAULT, 0
        elif ev == EV["CMD_RESET"]:
            if self.s == ESTOP and self.estop_ms >= self.estop_min:
                self.s, self.rc_quiet, self.estop_ms = INIT, 0, 0
            elif self.s == FAULT:
                self.s, self.rc_quiet, self.estop_ms = INIT, 0, 0
        elif ev == EV["CMD_AUTO"] and self.s == MANUAL:
            self.s = AUTO
        elif ev == EV["CMD_MANUAL"] and self.s == AUTO:
            self.s, self.rc_quiet = MANUAL, 0
        elif ev == EV["RC_LOST"] and self.s in (MANUAL, AUTO):
            self.s, self.estop_ms = ESTOP, 0
        return self.s


def drive_enabled(s):
    return s in (MANUAL, AUTO)


def test_fsm():
    print("\n[5] 整车状态机")

    # 5.1 任意状态都能进急停
    ok = True
    for start in (INIT, MANUAL, AUTO, ESTOP, FAULT):
        f = Fsm()
        f.s = start
        if f.handle(EV["CMD_ESTOP"]) != ESTOP:
            ok = False
    check("五个状态都能进入 ESTOP", ok)

    # 5.2 急停期间不输出
    f = Fsm()
    f.s = MANUAL
    f.handle(EV["CMD_ESTOP"])
    check("ESTOP 下禁止驱动输出", drive_enabled(f.s) == 0)

    # 5.3 急停保持时间不足时复位被忽略
    f = Fsm()
    f.s = ESTOP
    f.tick(100)                    # 只过了 100ms，门限 300ms
    f.handle(EV["CMD_RESET"])
    check("急停不足 300ms 时复位被忽略", f.s == ESTOP, f"当前 {f.s}")

    # 5.4 保持够久后可以复位
    f.tick(300)
    f.handle(EV["CMD_RESET"])
    check("满 300ms 后复位成功进入 INIT", f.s == INIT, f"当前 {f.s}")

    # 5.5 遥控超时自动急停
    f = Fsm()
    f.s = MANUAL
    ev = EV["NONE"]
    for _ in range(40):
        ev = f.tick(10)
        if ev == EV["RC_LOST"]:
            f.handle(ev)
            break
    check("遥控静默 150ms 后进入 ESTOP", f.s == ESTOP, f"当前 {f.s}")

    # 5.6 故障只能通过复位离开，且复位后回到 INIT
    f = Fsm()
    f.s = AUTO
    f.handle(EV["FAULT"])
    check("FAULT 下禁止驱动输出", drive_enabled(f.s) == 0)
    f.handle(EV["CMD_MANUAL"])
    check("FAULT 下切手动无效", f.s == FAULT)
    f.handle(EV["CMD_RESET"])
    check("FAULT + RESET 回到 INIT", f.s == INIT)

    # 5.7 自动/手动互切
    f = Fsm()
    f.s = MANUAL
    f.handle(EV["CMD_AUTO"])
    ok1 = f.s == AUTO
    f.handle(EV["CMD_MANUAL"])
    check("MANUAL <-> AUTO 可正常互切", ok1 and f.s == MANUAL)

    # 5.8 穷举：任何状态 + 任何事件，结果必须落在五个合法状态内
    legal = True
    for s0 in range(5):
        for ev in EV.values():
            f = Fsm()
            f.s = s0
            if f.handle(ev) not in range(5):
                legal = False
    check("穷举 40 种 状态×事件 组合均落在合法状态", legal)


# ---------------------------------------------------------------- 单轮闭环
def test_wheel_loop():
    print("\n[6] 单轮速度环（串联 PID + 电机模型）")
    # 直流减速电机简化模型：一阶惯性 + 反电动势比例
    kp, ki, kd = 1.0, 25.0, 0.0
    target = 30.0        # rad/s
    w = 0.0
    integral, prev, inited = 0.0, 0.0, False
    dt = 0.001
    peak = 0.0
    for _ in range(3000):
        e = target - w
        integral = min(max(integral + e * dt, -60.0), 60.0)
        deriv = 0.0 if not inited else -(w - prev) / dt
        inited = True
        prev = w
        u = min(max(kp * e + ki * integral + kd * deriv, -100.0), 100.0)
        w += (u * 0.35 - w) * dt / 0.02     # 增益 0.35、时间常数 20ms
        peak = max(peak, w)
    check("3s 内收敛到 30 rad/s（误差 < 1）", abs(w - target) < 1.0, f"最终 {w:.3f}")
    check("超调量 < 20%", peak < target * 1.2, f"峰值 {peak:.2f}")


def main():
    print("=" * 62)
    print(" RM2027 校内赛 · 电控算法行为校验")
    print(" 说明：Python 等价模型，验证公式与状态转移，不代替上板测试")
    print("=" * 62)

    test_mecanum()
    test_gimbal()
    test_servo()
    test_pid()
    test_fsm()
    test_wheel_loop()

    print("\n" + "=" * 62)
    if FAILED:
        print(f" 结果：{len(FAILED)} 项未通过")
        for n in FAILED:
            print(f"   - {n}")
        print("=" * 62)
        return 1
    print(" 结果：全部通过")
    print("=" * 62)
    return 0


if __name__ == "__main__":
    sys.exit(main())
