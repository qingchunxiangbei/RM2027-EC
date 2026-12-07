/**
  ******************************************************************************
  * @file    robot_fsm.h
  * @brief   整车状态机：初始化 / 手动 / 自动 / 急停 / 故障
  *
  * 这一块直接对应代码审查的三项：
  *   初始化流程、正常运行流程、错误处理、急停及恢复流程（15 分）
  *   所以状态和事件必须是显式枚举，不允许用一堆 bool 拼出隐式状态。
  ******************************************************************************
  */
#ifndef ROBOT_FSM_H
#define ROBOT_FSM_H

#include <stdint.h>

typedef enum
{
    FSM_INIT = 0,   /* 上电初始化：外设自检、IMU 零偏校准 */
    FSM_MANUAL,     /* 手动：跟随遥控/上位机指令 */
    FSM_AUTO,       /* 自动：跟随上位机下发的速度/位置指令 */
    FSM_ESTOP,      /* 急停：所有执行器输出为 0，只允许复位操作 */
    FSM_FAULT       /* 故障：需要断电重启或明确清除后才能离开 */
} fsm_state_t;

typedef enum
{
    EV_NONE = 0,
    EV_INIT_DONE,    /* 初始化完成 */
    EV_CMD_MANUAL,   /* 遥控/上位机请求切手动 */
    EV_CMD_AUTO,     /* 遥控/上位机请求切自动 */
    EV_CMD_ESTOP,    /* 急停（遥控拨杆、上位机命令、或软件保护触发） */
    EV_CMD_RESET,    /* 请求解除急停 */
    EV_RC_LOST,      /* 遥控信号超时 */
    EV_FAULT         /* 硬件异常：编码器无反馈、IMU 通信失败等 */
} fsm_event_t;

typedef struct
{
    fsm_state_t state;

    uint32_t rc_quiet_ms;        /* 距离上一帧合法遥控的时间 */
    uint32_t rc_timeout_ms;      /* 超过这个时间判定为失控 */

    uint32_t estop_hold_ms;      /* 已处于急停的时长 */
    uint32_t estop_min_hold_ms;  /* 急停最短保持时间，防止误触后立刻复位 */
} robot_fsm_t;

/**
  * @brief  初始化状态机，进入 FSM_INIT
  * @param  rc_timeout_ms       遥控超时门限，建议 100~200ms
  * @param  estop_min_hold_ms   急停最短保持时间，建议 300~500ms
  */
void fsm_init(robot_fsm_t *f, uint32_t rc_timeout_ms, uint32_t estop_min_hold_ms);

/**
  * @brief  周期调用，推进内部计时并产生超时事件
  * @param  dt_ms     距上次调用的毫秒数
  * @param  rc_alive  这一拍是否收到了合法遥控帧（1 = 有，0 = 没有）
  * @retval EV_RC_LOST（需要上层交给 fsm_handle 处理）或 EV_NONE
  *
  * 为什么要有 rc_alive 这个参数：
  *   状态机自己不可能知道「遥控还活着吗」——它只看到时间在走。
  *   如果不传这个信息，调用者就只能伸手去改结构体里的 rc_quiet_ms，
  *   等于把内部计时暴露给外面，封装就没了意义。
  */
fsm_event_t fsm_tick(robot_fsm_t *f, uint32_t dt_ms, int rc_alive);

/**
  * @brief  处理一个事件，返回新状态
  *
  * 允许的转移（其余组合一律忽略，状态不变）：
  *   INIT   + EV_INIT_DONE                -> MANUAL
  *   任意   + EV_CMD_ESTOP                -> ESTOP
  *   任意   + EV_FAULT                    -> FAULT
  *   ESTOP  + EV_CMD_RESET（保持够久）    -> INIT
  *   MANUAL + EV_CMD_AUTO                 -> AUTO
  *   AUTO   + EV_CMD_MANUAL               -> MANUAL
  *   MANUAL/AUTO + EV_RC_LOST             -> ESTOP
  *   FAULT  + EV_CMD_RESET                -> INIT
  */
fsm_state_t fsm_handle(robot_fsm_t *f, fsm_event_t ev);

/**
  * @brief  当前状态是否允许驱动电机
  * @retval 1 = 允许，0 = 必须输出 0（急停、故障、初始化阶段）
  */
uint8_t fsm_drive_enabled(fsm_state_t s);

/** 状态名，用于串口日志和答辩演示 */
const char *fsm_state_name(fsm_state_t s);

#endif /* ROBOT_FSM_H */
