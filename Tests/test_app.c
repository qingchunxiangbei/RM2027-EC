/**
  ******************************************************************************
  * @file    test_app.c
  * @brief   应用层逻辑联调：不开板、不接电机，验证「什么情况下车会动」
  *
  * 这不是单元测试框架，只有一行行 assert 和打印。
  * 目的是让「急停真的会停」这类结论有证据，而不是靠肉眼读代码点头。
  ******************************************************************************
  */
#include <stdio.h>
#include <math.h>

#include "app_task.h"
#include "robot_fsm.h"
#include "bsp_stub.h"
#include "bsp_motor.h"

static int s_pass;
static int s_fail;

static void check(int cond, const char *what)
{
    if (cond != 0) {
        s_pass++;
        printf("  PASS  %s\n", what);
    } else {
        s_fail++;
        printf("  FAIL  %s\n", what);
    }
}

static void run_1khz(int ms)
{
    int i;
    for (i = 0; i < ms; i++) {
        app_1khz();
    }
}

static int any_duty_above(float th)
{
    int i;
    for (i = 0; i < BSP_MOTOR_NUM; i++) {
        if (stub_get_duty(i) > th) { return 1; }
    }
    return 0;
}

int main(void)
{
    int i;

    printf("[1] 上电：初始化后应为手动态，且四路输出为 0\n");
    check(app_init() == 0, "app_init 返回 0");
    check(app_get_state() == (int)FSM_MANUAL, "状态 = FSM_MANUAL");
    check(any_duty_above(0.001f) == 0, "四路占空比全为 0");

    printf("[2] 遥控前进：推杆后应有一路以上输出 > 0\n");
    stub_set_axes(0.0f, 1.0f, 0.0f);
    run_1khz(200);
    check(any_duty_above(0.02f) == 1, "存在占空比 > 2% 的通道");
    check(app_get_state() == (int)FSM_MANUAL, "状态仍为 FSM_MANUAL");

    printf("[3] 遥控失联：150ms 无帧后必须停（跑 170ms）\n");
    stub_set_rc_alive(0);
    run_1khz(170);
    check(app_get_state() == (int)FSM_ESTOP, "状态切到 FSM_ESTOP");
    check(any_duty_above(0.0f) == 0, "四路占空比全部归零");

    printf("[4] 云台：20ms 任务输出的 CCR 必须落在 500..2500\n");
    stub_set_rc_alive(1);
    app_init();
    stub_set_axes(0.0f, 0.0f, 0.0f);
    stub_set_attitude(30.0f, 5.0f);
    for (i = 0; i < 50; i++) { app_20ms(); }
    check(stub_get_ccr(0) >= 500u && stub_get_ccr(0) <= 2500u, "yaw CCR 在 500..2500");
    check(stub_get_ccr(1) >= 500u && stub_get_ccr(1) <= 2500u, "pitch CCR 在 500..2500");

    printf("[5] 静止抖动：摇杆 3%% 不应产生输出（死区生效）\n");
    stub_set_attitude(0.0f, 0.0f);
    stub_set_axes(0.03f, 0.03f, 0.03f);
    app_init();
    run_1khz(100);
    check(any_duty_above(0.0f) == 0, "死区内四路输出为 0");

    printf("\n结果：%d 通过，%d 失败\n", s_pass, s_fail);
    return (s_fail == 0) ? 0 : 1;
}
