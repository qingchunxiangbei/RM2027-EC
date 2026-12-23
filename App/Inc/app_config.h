#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* 应用层可调常数集中处（单一事实来源）。
 *
 * 借鉴开源参考：北极熊 StandardRobotpp 的 application/robot_param_*.h
 *（一套代码按车型选参数）、厦大 RCS 2026 的 robot_def.h（参数集中、拒绝散落硬编码）。
 *
 * 规矩：
 *   - app_task.c 里不再写裸数字，全部 #include 这个头文件；
 *   - 机械组给了实测值就改这里；评审问「这个数哪来的」只需指这里；
 *   - 单位写在名字里；没标定的项带 TODO(标定)，别装作已经量过。
 *   - App 层是纯 C，所以用宏而不是 constexpr；等哪天真迁 C++ 再换结构体也不迟。
 */

/* —— 车体几何（m）—— */
#define APP_GEOM_HALF_WHEELBASE_M   0.150f   /* 前后轮中心距的一半；TODO(标定) */
#define APP_GEOM_HALF_TRACK_M       0.180f   /* 左右轮中心距的一半；TODO(标定) */
#define APP_GEOM_WHEEL_RADIUS_M     0.040f   /* 轮半径（65 mm 轮填 0.0325f）；TODO(标定) */

/* —— 底盘运动与限幅 —— */
#define APP_MAX_WHEEL_RADPS          40.0f   /* 单轮上限（rad/s），超了等比例缩，不是截断 */
#define APP_PID_OUT_LIMIT          1000.0f   /* PID 输出归一化到 ±1000，再折算占空比 */
#define APP_PID_I_LIMIT             800.0f   /* 积分分离门限（输出饱和前先掐积分） */
#define APP_CMD_SPEED_SCALE           1.2f   /* 摇杆推到底 = 1.2 m/s */
#define APP_CMD_YAW_SCALE             3.0f   /* 摇杆推到底 = 3.0 rad/s */
#define APP_RC_DEADZONE               0.05f  /* 摇杆中位死区（3%~5% 抖动）；TODO(标定) */

/* —— 云台舵机（双轴，-90..+90 度 <-> 500..2500 us）—— */
#define APP_SERVO_MIN_DEG           -90.0f   /* 机械允许最小角度（度）；TODO(标定) */
#define APP_SERVO_MAX_DEG            90.0f   /* 机械允许最大角度（度）；TODO(标定) */
#define APP_SERVO_PULSE_MIN_US      500.0f   /* 最小角度对应脉宽（us） */
#define APP_SERVO_PULSE_MAX_US     2500.0f   /* 最大角度对应脉宽（us） */
#define APP_SERVO_TICK_HZ      1000000.0f    /* 1 MHz 计数 → CCR 等于微秒数 */

/* —— 通讯与节奏 —— */
#define APP_RC_TIMEOUT_MS             150u   /* 遥控多久没收到帧算掉线（ms） */
#define APP_ESTOP_HOLD_MS             300u   /* 急停保持时间（ms） */
#define APP_LOOP_MS                     1u   /* 底盘控制周期（ms），1 kHz */

#endif /* APP_CONFIG_H */
