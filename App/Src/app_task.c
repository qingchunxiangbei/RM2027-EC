/**
  ******************************************************************************
  * @file    app_task.c
  * @brief   应用层接线：Bsp 的数据 → Algo 的算法 → Bsp 的输出
  *
  * 这一层只做三件事：判断（能不能开）、调度（什么时候算）、搬运（数据往哪走）。
  * 出现的每个数字都要能回答「这个值从哪来」，所以常量集中放在 App/Inc/app_config.h。
  ******************************************************************************
  */
#include "app_task.h"
#include "app_config.h"

#include "robot_fsm.h"
#include "pid.h"
#include "mecanum.h"
#include "gimbal.h"

#include "bsp_motor.h"
#include "bsp_encoder.h"
#include "bsp_imu.h"
#include "bsp_servo.h"
#include "bsp_rc.h"

/* ---------------------------------------------------------------- 配置 */
/* 所有可调常数都在 App/Inc/app_config.h（单一事实来源）；这里只把结构体实例
 * 按配置填好，不要再往这个文件里塞数字。改参数请改 app_config.h。 */
static const chassis_geom_t s_geom = {
    APP_GEOM_HALF_WHEELBASE_M,   /* half_wheelbase  前后轮距的一半 (m) */
    APP_GEOM_HALF_TRACK_M,       /* half_track      左右轮距的一半 (m) */
    APP_GEOM_WHEEL_RADIUS_M      /* wheel_radius    轮半径 (m) */
};

static const gimbal_cfg_t s_servo = {
    APP_SERVO_MIN_DEG,           /* servo_min_deg */
    APP_SERVO_MAX_DEG,           /* servo_max_deg */
    APP_SERVO_PULSE_MIN_US,      /* pulse_min_us */
    APP_SERVO_PULSE_MAX_US       /* pulse_max_us */
};

/* ---------------------------------------------------------------- 状态 */
static robot_fsm_t  s_fsm;
static pid_t        s_pid[4];
static float        s_yaw_target;    /* 云台锁定的世界朝向（度） */
static float        s_pitch_target;  /* 云台俯仰目标（度） */

/* ---------------------------------------------------------------- 内部 */
static float app_rc_deadzone(float v)
{
    /* 摇杆中位有 3%~5% 的抖动，不设死区车会自己缓慢漂 */
    const float dz = APP_RC_DEADZONE;
    if (v > -dz && v < dz) {
        return 0.0f;
    }
    return v;
}

static void app_drive(float vx, float vy, float wz)
{
    wheel_speed_t tgt;
    chassis_vel_t cmd;
    int i;

    cmd.vx = vx;
    cmd.vy = vy;
    cmd.wz = wz;

    mecanum_inverse(&s_geom, cmd, &tgt);
    (void)mecanum_limit(&tgt, APP_MAX_WHEEL_RADPS);

    for (i = 0; i < BSP_MOTOR_NUM; i++) {
        float meas = bsp_encoder_get_rpm(i);
        float out  = pid_update(&s_pid[i], tgt.w[i], meas, (float)APP_LOOP_MS / 1000.0f);
        float duty = out / APP_PID_OUT_LIMIT;   /* −1.0 .. +1.0 */
        bsp_motor_dir_t dir;

        if (duty >= 0.0f) {
            dir = BSP_MOTOR_DIR_FWD;
        } else {
            dir = BSP_MOTOR_DIR_REV;
            duty = -duty;
        }
        (void)bsp_motor_set(i, duty, dir);
    }
}

/* ---------------------------------------------------------------- 对外 */
int app_init(void)
{
    int i;

    bsp_motor_init();
    bsp_motor_stop_all();          /* 先确保输出为 0，再谈别的 */
    bsp_encoder_init();
    bsp_servo_init();
    bsp_servo_center();
    bsp_rc_init();

    if (bsp_imu_init() != 0) {
        /* IMU 失败不阻止启动，但云台自稳必须禁用 —— 没有姿态还去补偿
         * 会把舵机打到限位，比不补偿更危险 */
        s_pitch_target = 0.0f;
        s_yaw_target = 0.0f;
    }

    for (i = 0; i < BSP_MOTOR_NUM; i++) {
        pid_init(&s_pid[i], 1.0f, 25.0f, 0.0f,
                 -APP_PID_OUT_LIMIT, APP_PID_OUT_LIMIT, APP_PID_I_LIMIT);
    }

    fsm_init(&s_fsm, APP_RC_TIMEOUT_MS, APP_ESTOP_HOLD_MS);
    fsm_handle(&s_fsm, EV_INIT_DONE);
    return 0;
}

void app_1khz(void)
{
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    int   rc = bsp_rc_get_axes(&x, &y, &w);
    fsm_event_t ev = fsm_tick(&s_fsm, APP_LOOP_MS, (rc == 0) ? 1 : 0);

    if (ev != EV_NONE) {
        (void)fsm_handle(&s_fsm, ev);
    }
    if (bsp_rc_estop_active() != 0) {
        (void)fsm_handle(&s_fsm, EV_CMD_ESTOP);
    }

    /* 唯一允许驱动的判断点。放在这里而不是散在各处，
     * 是为了让「什么情况下车能动」只有一个答案 */
    if (fsm_drive_enabled(s_fsm.state) == 0) {
        bsp_motor_stop_all();
        return;
    }

    app_drive(app_rc_deadzone(y) * APP_CMD_SPEED_SCALE,
              app_rc_deadzone(x) * APP_CMD_SPEED_SCALE,
              app_rc_deadzone(w) * APP_CMD_YAW_SCALE);
}

void app_20ms(void)
{
    float chassis_yaw = 0.0f;
    float chassis_pitch = 0.0f;
    float out_yaw = 0.0f;
    float out_pitch = 0.0f;

    if (fsm_drive_enabled(s_fsm.state) == 0) {
        bsp_servo_center();
        return;
    }
    if (bsp_imu_get_euler(&chassis_yaw, &chassis_pitch) != 0) {
        return;   /* 本周期没有新数据，保持上一帧输出，不要清零 */
    }

    /* 目标朝向跟着底盘走 = 不自稳；目标朝向不变 = 自稳。
     * 这里先用「锁定上电时的朝向」，后续接遥控拨杆切换 */
    if (s_yaw_target == 0.0f && s_pitch_target == 0.0f) {
        s_yaw_target = chassis_yaw;
    }

    gimbal_solve(&s_servo, s_yaw_target, s_pitch_target,
                 chassis_yaw, chassis_pitch, &out_yaw, &out_pitch);

    (void)bsp_servo_set_ccr(0, gimbal_deg_to_ccr(&s_servo, out_yaw, APP_SERVO_TICK_HZ));
    (void)bsp_servo_set_ccr(1, gimbal_deg_to_ccr(&s_servo, out_pitch, APP_SERVO_TICK_HZ));
}

int app_get_state(void)
{
    return (int)s_fsm.state;
}
