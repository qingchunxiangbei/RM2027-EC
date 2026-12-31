/**
  ******************************************************************************
  * @file    app_task.c
  * @brief   【伪代码 · 你来改】应用层接线：Bsp 的数据 → Algo 的算法 → Bsp 的输出
  *
  * 这一层只做三件事：判断（能不能开）、调度（什么时候算）、搬运（数据往哪走）。
  * 数字一律来自 App/Inc/app_config.h，不要在这个文件里写魔法数。
  *
  * 判卷：bash tools/host_check.sh —— Tests/test_app.c 五组：
  *   [1] 上电：app_init() 后状态 = FSM_MANUAL，四路占空比 0
  *   [2] 推杆前进：有通道占空比 > 2%
  *   [3] 遥控失联 150ms：状态 = FSM_ESTOP，四路占空比 0
  *   [4] 20ms 任务：两路舵机 CCR 落在 500..2500
  *   [5] 摇杆 3% 死区内：四路输出 0
  * 示例：docs/91-答案示例.md 的「app_task.c」一节（或 git show main:App/Src/app_task.c）
  ******************************************************************************
  */
#include "app_task.h"

/* ============================================================================
 * 伪代码（这一个文件最长，按 0 → 4 的顺序写；下面提到的名字都要你补出来）
 * ----------------------------------------------------------------------------
 * 0) 补 include:
 *      app_config.h, robot_fsm.h, pid.h, mecanum.h, gimbal.h,
 *      bsp_motor.h, bsp_encoder.h, bsp_imu.h, bsp_servo.h, bsp_rc.h
 * 1) 两个文件级常量结构体（用 app_config.h 里的宏填，别写数字）:
 *      static const chassis_geom_t s_geom  = { APP_GEOM_HALF_WHEELBASE_M,
 *                                              APP_GEOM_HALF_TRACK_M,
 *                                              APP_GEOM_WHEEL_RADIUS_M };
 *      static const gimbal_cfg_t   s_servo = { APP_SERVO_MIN_DEG, APP_SERVO_MAX_DEG,
 *                                              APP_SERVO_PULSE_MIN_US, APP_SERVO_PULSE_MAX_US };
 * 2) 文件级状态:
 *      static robot_fsm_t s_fsm;
 *      static pid_t       s_pid[4];
 *      static float       s_yaw_target;    // 云台锁定的世界朝向（度）
 *      static float       s_pitch_target;  // 云台俯仰目标（度）
 * 3) 两个 static 小助手（写在 app_init 前面）:
 *    app_rc_deadzone(v):
 *        若 -APP_RC_DEADZONE < v < APP_RC_DEADZONE -> return 0.0f
 *        否则 return v
 *    app_drive(vx, vy, wz):
 *        cmd = { vx, vy, wz }
 *        mecanum_inverse(&s_geom, cmd, &tgt)
 *        (void)mecanum_limit(&tgt, APP_MAX_WHEEL_RADPS)
 *        for i = 0..BSP_MOTOR_NUM-1:
 *            meas = bsp_encoder_get_rpm(i)
 *            out  = pid_update(&s_pid[i], tgt.w[i], meas, (float)APP_LOOP_MS / 1000.0f)
 *            duty = out / APP_PID_OUT_LIMIT            // -1.0 .. +1.0
 *            若 duty >= 0 -> dir = BSP_MOTOR_DIR_FWD
 *            否则         -> dir = BSP_MOTOR_DIR_REV;  duty = -duty
 *            (void)bsp_motor_set(i, duty, dir)
 * 4) 四个对外函数：见下面各自的函数体
 * ========================================================================== */

int app_init(void)
{
    /* 伪代码：
     *   (1) 先让外设全停住: bsp_motor_init(); bsp_motor_stop_all();
     *       bsp_encoder_init();
     *       bsp_servo_init(); bsp_servo_center();
     *       bsp_rc_init();
     *   (2) 若 bsp_imu_init() != 0:
     *           s_yaw_target = 0; s_pitch_target = 0;   // 不拦启动，但关掉自稳
     *   (3) for i = 0..BSP_MOTOR_NUM-1:
     *           pid_init(&s_pid[i], 1.0f, 25.0f, 0.0f,
     *                    -APP_PID_OUT_LIMIT, APP_PID_OUT_LIMIT, APP_PID_I_LIMIT);
     *   (4) fsm_init(&s_fsm, APP_RC_TIMEOUT_MS, APP_ESTOP_HOLD_MS);
     *       (void)fsm_handle(&s_fsm, EV_INIT_DONE);        // 送进 MANUAL
     *   (5) return 0;
     */
    return 0;
}

void app_1khz(void)
{
    /* 伪代码：
     *   局部变量: float x = 0, y = 0, w = 0;  int rc;  fsm_event_t ev;
     *   (1) rc = bsp_rc_get_axes(&x, &y, &w)
     *       ev = fsm_tick(&s_fsm, APP_LOOP_MS, (rc == 0) ? 1 : 0)
     *       若 ev != EV_NONE -> (void)fsm_handle(&s_fsm, ev)
     *   (2) 若 bsp_rc_estop_active() != 0 -> (void)fsm_handle(&s_fsm, EV_CMD_ESTOP)
     *   (3) 若 fsm_drive_enabled(s_fsm.state) == 0:
     *           bsp_motor_stop_all();  return;      // 唯一允许驱动的判断点
     *   (4) app_drive( app_rc_deadzone(y) * APP_CMD_SPEED_SCALE,   // y 是前后
     *                  app_rc_deadzone(x) * APP_CMD_SPEED_SCALE,   // x 是左右
     *                  app_rc_deadzone(w) * APP_CMD_YAW_SCALE );
     */
}

void app_20ms(void)
{
    /* 伪代码：
     *   局部变量: float chassis_yaw = 0, chassis_pitch = 0;
     *             float out_yaw = 0, out_pitch = 0;
     *   (1) 若 fsm_drive_enabled(s_fsm.state) == 0 -> bsp_servo_center();  return
     *   (2) 若 bsp_imu_get_euler(&chassis_yaw, &chassis_pitch) != 0
     *           -> return      // 这一拍没新数据：保持上一帧输出，别清零
     *   (3) 若 s_yaw_target == 0 且 s_pitch_target == 0
     *           -> s_yaw_target = chassis_yaw     // 上电第一次：锁定当前朝向
     *   (4) gimbal_solve(&s_servo, s_yaw_target, s_pitch_target,
     *                    chassis_yaw, chassis_pitch, &out_yaw, &out_pitch)
     *   (5) (void)bsp_servo_set_ccr(0, gimbal_deg_to_ccr(&s_servo, out_yaw,   APP_SERVO_TICK_HZ))
     *       (void)bsp_servo_set_ccr(1, gimbal_deg_to_ccr(&s_servo, out_pitch, APP_SERVO_TICK_HZ))
     */
}

int app_get_state(void)
{
    /* 伪代码：
     *   return (int)s_fsm.state;
     */
    return 0;
}
