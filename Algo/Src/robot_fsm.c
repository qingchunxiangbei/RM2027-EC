/**
  ******************************************************************************
  * @file    robot_fsm.c
  * @brief   整车状态机实现
  ******************************************************************************
  */
#include "robot_fsm.h"

void fsm_init(robot_fsm_t *f, uint32_t rc_timeout_ms, uint32_t estop_min_hold_ms)
{
    if (f == 0)
    {
        return;
    }

    f->state             = FSM_INIT;
    f->rc_quiet_ms       = 0u;
    f->rc_timeout_ms     = rc_timeout_ms;
    f->estop_hold_ms     = 0u;
    f->estop_min_hold_ms = estop_min_hold_ms;
}

fsm_event_t fsm_tick(robot_fsm_t *f, uint32_t dt_ms, int rc_alive)
{
    fsm_event_t ev = EV_NONE;

    if (f == 0)
    {
        return EV_NONE;
    }

    /* 遥控静默计时只对"需要跟人走"的状态有意义 */
    if ((f->state == FSM_MANUAL) || (f->state == FSM_AUTO))
    {
        if (rc_alive != 0)
        {
            f->rc_quiet_ms = 0u;          /* 收到帧，静默计时清零 */
        }
        else
        {
            f->rc_quiet_ms += dt_ms;
            if ((f->rc_timeout_ms > 0u) && (f->rc_quiet_ms >= f->rc_timeout_ms))
            {
                ev = EV_RC_LOST;
            }
        }
    }
    else
    {
        f->rc_quiet_ms = 0u;
    }

    if (f->state == FSM_ESTOP)
    {
        f->estop_hold_ms += dt_ms;
    }

    return ev;
}

fsm_state_t fsm_handle(robot_fsm_t *f, fsm_event_t ev)
{
    if (f == 0)
    {
        return FSM_FAULT;
    }

    switch (ev)
    {
        case EV_INIT_DONE:
            if (f->state == FSM_INIT)
            {
                f->state         = FSM_MANUAL;
                f->rc_quiet_ms   = 0u;
                f->estop_hold_ms = 0u;
            }
            break;

        case EV_CMD_ESTOP:
            /* 从任何状态都可以进急停，包括已经在急停时再按一次（重计时） */
            f->state         = FSM_ESTOP;
            f->estop_hold_ms = 0u;
            break;

        case EV_FAULT:
            /* 故障优先级高于手动/自动，但不覆盖已有急停的计时语义 */
            f->state         = FSM_FAULT;
            f->estop_hold_ms = 0u;
            break;

        case EV_CMD_RESET:
            if (f->state == FSM_ESTOP)
            {
                /* 保持时间不够时忽略复位请求，避免抖动误触发 */
                if (f->estop_hold_ms >= f->estop_min_hold_ms)
                {
                    f->state         = FSM_INIT;
                    f->rc_quiet_ms   = 0u;
                    f->estop_hold_ms = 0u;
                }
            }
            else if (f->state == FSM_FAULT)
            {
                /* 故障只能"重启式"恢复：回到 INIT 重新做一遍自检 */
                f->state         = FSM_INIT;
                f->rc_quiet_ms   = 0u;
                f->estop_hold_ms = 0u;
            }
            else
            {
                /* 手动/自动下收到复位请求，忽略 */
            }
            break;

        case EV_CMD_AUTO:
            if (f->state == FSM_MANUAL)
            {
                f->state = FSM_AUTO;
            }
            break;

        case EV_CMD_MANUAL:
            if (f->state == FSM_AUTO)
            {
                f->state       = FSM_MANUAL;
                f->rc_quiet_ms = 0u;
            }
            break;

        case EV_RC_LOST:
            if ((f->state == FSM_MANUAL) || (f->state == FSM_AUTO))
            {
                f->state         = FSM_ESTOP;
                f->estop_hold_ms = 0u;
            }
            break;

        case EV_NONE:
        default:
            break;
    }

    return f->state;
}

uint8_t fsm_drive_enabled(fsm_state_t s)
{
    /* 只有手动和自动允许输出，其余四个状态一律输出 0 */
    return ((s == FSM_MANUAL) || (s == FSM_AUTO)) ? 1u : 0u;
}

const char *fsm_state_name(fsm_state_t s)
{
    static const char *const names[] = { "INIT", "MANUAL", "AUTO", "ESTOP", "FAULT" };

    if ((uint8_t)s > (uint8_t)FSM_FAULT)
    {
        return "?";
    }
    return names[s];
}
