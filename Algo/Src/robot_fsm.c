/**
  ******************************************************************************
  * @file    robot_fsm.c
  * @brief   【伪代码 · 你来改】整车状态机实现
  *
  * 转移规则表在头文件 Algo/Inc/robot_fsm.h 的 fsm_handle 注释里（照那张表写）
  * 判卷：bash tools/host_check.sh
  *    - test_app [1] 上电后必须停在 MANUAL 且四路输出为 0
  *    - test_app [3] 遥控失联 150ms → 必须进 ESTOP 且占空比全为 0
  * 示例：docs/91-答案示例.md 的「robot_fsm.c」一节（或 git show main:Algo/Src/robot_fsm.c）
  ******************************************************************************
  */
#include "robot_fsm.h"

void fsm_init(robot_fsm_t *f, uint32_t rc_timeout_ms, uint32_t estop_min_hold_ms)
{
    /* 伪代码：
     *   (1) 若 f 为空 -> return
     *   (2) f->state = FSM_INIT
     *   (3) f->rc_quiet_ms = 0u
     *   (4) f->rc_timeout_ms = rc_timeout_ms
     *   (5) f->estop_hold_ms = 0u
     *   (6) f->estop_min_hold_ms = estop_min_hold_ms
     */
    (void)rc_timeout_ms;
    (void)estop_min_hold_ms;
    if (f != 0)
    {
        f->state = FSM_INIT;
    }
}

fsm_event_t fsm_tick(robot_fsm_t *f, uint32_t dt_ms, int rc_alive)
{
    /* 伪代码：
     *   局部变量: fsm_event_t ev = EV_NONE;
     *   (1) 若 f 为空 -> return EV_NONE
     *   (2) 若 state 是 MANUAL 或 AUTO:
     *           若 rc_alive != 0 -> rc_quiet_ms = 0
     *           否则 -> rc_quiet_ms += dt_ms
     *                   若 rc_timeout_ms > 0 且 rc_quiet_ms >= rc_timeout_ms
     *                       ev = EV_RC_LOST
     *       否则（其它状态）-> rc_quiet_ms = 0
     *   (3) 若 state == FSM_ESTOP -> estop_hold_ms += dt_ms
     *   (4) return ev
     */
    (void)f;
    (void)dt_ms;
    (void)rc_alive;
    return EV_NONE;
}

fsm_state_t fsm_handle(robot_fsm_t *f, fsm_event_t ev)
{
    /* 伪代码：
     *   (1) 若 f 为空 -> return FSM_FAULT
     *   (2) switch (ev):
     *       EV_INIT_DONE : 若 state == INIT  -> state = MANUAL;  rc_quiet_ms = 0; estop_hold_ms = 0
     *       EV_CMD_ESTOP : 任意状态 -> state = ESTOP; estop_hold_ms = 0
     *       EV_FAULT     : 任意状态 -> state = FAULT; estop_hold_ms = 0
     *       EV_CMD_RESET :
     *           state == ESTOP: 只有 estop_hold_ms >= estop_min_hold_ms 才
     *                           -> state = INIT; rc_quiet_ms = 0; estop_hold_ms = 0
     *           state == FAULT: -> state = INIT; rc_quiet_ms = 0; estop_hold_ms = 0
     *           其它状态: 忽略
     *       EV_CMD_AUTO  : 若 state == MANUAL -> state = AUTO
     *       EV_CMD_MANUAL: 若 state == AUTO   -> state = MANUAL; rc_quiet_ms = 0
     *       EV_RC_LOST   : 若 state 是 MANUAL 或 AUTO -> state = ESTOP; estop_hold_ms = 0
     *       EV_NONE / default: 什么也不做
     *   (3) return f->state
     */
    (void)ev;
    if (f == 0)
    {
        return FSM_FAULT;
    }
    return f->state;
}

uint8_t fsm_drive_enabled(fsm_state_t s)
{
    /* 伪代码：
     *   return (s == FSM_MANUAL || s == FSM_AUTO) ? 1u : 0u
     */
    (void)s;
    return 0u;
}

const char *fsm_state_name(fsm_state_t s)
{
    /* 伪代码：
     *   名字表（按枚举顺序）: "INIT", "MANUAL", "AUTO", "ESTOP", "FAULT"
     *   若 (uint8_t)s > (uint8_t)FSM_FAULT -> return "?"
     *   return 名字表[s]
     */
    (void)s;
    return "?";
}
