#ifndef BSP_STUB_H
#define BSP_STUB_H

#include <stdint.h>

/* 测试注入点：只有 Tests 下的测试文件用，固件不 include 这个文件。
 * 有了它，App 的逻辑可以在没有板子的情况下被真正驱动一遍。
 */

void         stub_set_axes(float x, float y, float w);
void         stub_set_rc_alive(int alive);
void         stub_set_attitude(float yaw_deg, float pitch_deg);
float        stub_get_duty(int ch);
uint32_t     stub_get_ccr(int ch);

/* v1 新增四模块的读写口（D02 合同 / D03 起测试用） */
int          stub_get_led_status(void);
void         stub_get_led_rgb(uint8_t *r, uint8_t *g, uint8_t *b);
void         stub_nf04_push(const uint8_t *data, uint8_t len);
void         stub_set_sense(float volt, float amp, float degc);

#endif /* BSP_STUB_H */
