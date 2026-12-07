#ifndef APP_TASK_H
#define APP_TASK_H

/* 应用层入口：把 Bsp 的数据喂给 Algo，把 Algo 的输出喂给 Bsp。
 * 这一层只做「决定」，不做「计算」也不碰寄存器。
 */

/* 上电调用一次。放在 main.c 的 USER CODE BEGIN 2 里。
 * 返回 0 表示全部外设自检通过；非 0 时进入 FSM_FAULT，电机保持关断。
 */
int app_init(void);

/* 1 kHz 周期调用（建议在 TIM 中断或主循环里按时基调用）。
 * 内部做：遥控超时判断 → 状态机 → 运动学 → 四轮闭环 → 输出
 */
void app_1khz(void);

/* 20 ms 周期调用：云台自稳。与底盘解耦，底盘抖动不影响云台。 */
void app_20ms(void);

/* 当前状态（给调试串口和 LED 用）。 */
int app_get_state(void);

#endif /* APP_TASK_H */
