/**
  ******************************************************************************
  * @file    bsp_stub.c
  * @brief   Bsp 的空实现，只用于「主机侧编译 + 逻辑联调」
  *
  * 作用有两个：
  *   1. 板子还没到时，让 App/Algo 能真的编译、能跑起来看逻辑对不对
  *   2. 板子到了之后，真实现写在 Bsp/Src/，这个文件只留在 Tests/ 里，
  *      不参与固件编译（构建时不会把它加进去）
  *
  * 这里没有任何硬件相关代码，返回值全是可预测的假数据 ——
  * 假数据能暴露逻辑错误（比如除零、状态跳错），但不能验证电机转不转。
  ******************************************************************************
  */
#include "bsp_motor.h"
#include "bsp_encoder.h"
#include "bsp_imu.h"
#include "bsp_servo.h"
#include "bsp_rc.h"
#include "bsp_can.h"
#include "bsp_led.h"
#include "bsp_nf04.h"
#include "bsp_sense.h"
#include "bsp_laser.h"
#include "bsp_stub.h"

static int      s_motor_inited;
static float    s_duty[BSP_MOTOR_NUM];
static int      s_dir[BSP_MOTOR_NUM];
static float    s_wheel[BSP_MOTOR_NUM];   /* 假编码器：一阶跟随目标 */
static float    s_yaw = 12.5f;
static float    s_pitch = -3.0f;
static uint32_t s_ccr[BSP_SERVO_NUM];
static float    s_axis_x, s_axis_y, s_axis_w;
static int      s_rc_ok = 1;
static uint32_t s_tick = 1000u;

/* ------------------------------------------------------------ motor */
void bsp_motor_init(void)
{
    int i;
    for (i = 0; i < BSP_MOTOR_NUM; i++) {
        s_duty[i] = 0.0f;
        s_dir[i] = 1;
    }
    s_motor_inited = 1;
}

int bsp_motor_set(int ch, float duty, bsp_motor_dir_t dir)
{
    if (ch < 0 || ch >= BSP_MOTOR_NUM) {
        return -1;
    }
    if (s_motor_inited == 0) {
        return -2;
    }
    if (duty < 0.0f) { duty = 0.0f; }
    if (duty > 1.0f) { duty = 1.0f; }
    s_duty[ch] = duty;
    s_dir[ch] = (dir == BSP_MOTOR_DIR_FWD) ? 1 : -1;
    /* 假轮速：占空比 × 60 rad/s，一阶惯量 */
    s_wheel[ch] += ((duty * 60.0f * (float)s_dir[ch]) - s_wheel[ch]) * 0.05f;
    return 0;
}

void bsp_motor_stop_all(void)
{
    int i;
    for (i = 0; i < BSP_MOTOR_NUM; i++) {
        s_duty[i] = 0.0f;
        s_wheel[i] = 0.0f;
    }
}

/* ---------------------------------------------------------- encoder */
void bsp_encoder_init(void) { }
float bsp_encoder_get_rpm(int ch)
{
    if (ch < 0 || ch >= BSP_ENCODER_NUM) { return 0.0f; }
    return s_wheel[ch];
}
int32_t bsp_encoder_get_count(int ch) { (void)ch; return 0; }
void bsp_encoder_reset(void) { }

/* -------------------------------------------------------------- imu */
int bsp_imu_init(void) { return 0; }
int bsp_imu_get_euler(float *yaw, float *pitch)
{
    if (yaw == 0 || pitch == 0) { return -2; }
    *yaw = s_yaw;
    *pitch = s_pitch;
    return 0;
}
int bsp_imu_get_yaw_rate(float *radps) { if (radps == 0) { return -2; } *radps = 0.0f; return 0; }

/* ------------------------------------------------------------ servo */
void bsp_servo_init(void) { s_ccr[0] = 1500u; s_ccr[1] = 1500u; }
int bsp_servo_set_ccr(int ch, uint32_t ccr)
{
    if (ch < 0 || ch >= BSP_SERVO_NUM) { return -1; }
    s_ccr[ch] = ccr;
    return 0;
}
void bsp_servo_center(void) { s_ccr[0] = 1500u; s_ccr[1] = 1500u; }

/* --------------------------------------------------------------- rc */
void bsp_rc_init(void) { s_axis_x = 0.0f; s_axis_y = 0.0f; s_axis_w = 0.0f; }
int bsp_rc_get_axes(float *x, float *y, float *w)
{
    if (x == 0 || y == 0 || w == 0) { return -1; }
    if (s_rc_ok == 0) { return -2; }
    *x = s_axis_x;
    *y = s_axis_y;
    *w = s_axis_w;
    return 0;
}
uint16_t bsp_rc_get_switches(void) { return 0u; }
int bsp_rc_estop_active(void) { return 0; }
uint32_t bsp_rc_last_rx_ms(void) { s_tick += 1u; return s_tick; }

/* -------------------------------------------------------------- can */
int bsp_can_init(uint32_t baud) { (void)baud; return 0; }
int bsp_can_send(uint32_t id, const uint8_t *data, uint8_t len)
{
    (void)id; (void)data; (void)len;
    return 0;
}
void bsp_can_on_rx(bsp_can_rx_cb_t cb) { (void)cb; }
void bsp_can_set_loopback(int enable) { (void)enable; }

/* --------------------------------------------------------------- led */
static int     s_led_status;
static uint8_t s_rgb[3];

void bsp_led_init(void)
{
    s_led_status = 0;
    s_rgb[0] = 0u;
    s_rgb[1] = 0u;
    s_rgb[2] = 0u;
}

void bsp_led_status(int on)
{
    s_led_status = (on != 0) ? 1 : 0;
}

void bsp_led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    s_rgb[0] = r;
    s_rgb[1] = g;
    s_rgb[2] = b;
}

void bsp_led_refresh(void)
{
    /* 桩：不真的发 WS2812b 时序，D11 换真实现 */
}

/* -------------------------------------------------------------- nf04 */
static int      s_nf04_inited;
static uint8_t  s_nf04_rx[32];
static uint8_t  s_nf04_rx_len;    /* 0 = 没有待读的包 */
static uint32_t s_nf04_tick;      /* 假时钟：每次推包 +1 */
static uint32_t s_nf04_last_rx;   /* 0 = 从没收到过 */

int bsp_nf04_init(void)
{
    s_nf04_inited = 1;
    s_nf04_rx_len = 0u;
    s_nf04_last_rx = 0u;
    return 0;
}

int bsp_nf04_read(uint8_t *buf, uint8_t *len)
{
    uint8_t n;
    uint8_t i;

    if (buf == 0 || len == 0) { return -1; }
    if (s_nf04_inited == 0) { return -1; }

    n = s_nf04_rx_len;
    if (n > *len) { n = *len; }       /* 缓冲区不够就截断 */
    for (i = 0u; i < n; i++) {
        buf[i] = s_nf04_rx[i];
    }
    *len = n;
    s_nf04_rx_len = 0u;               /* 一包只给一次 */
    return 0;
}

int bsp_nf04_send(const uint8_t *buf, uint8_t len)
{
    (void)buf;
    (void)len;
    return 0;
}

uint32_t bsp_nf04_last_rx_ms(void)
{
    return s_nf04_last_rx;
}

/* ------------------------------------------------------------- sense */
static int   s_sense_inited;
static float s_volt = 7.4f;
static float s_amp  = 0.0f;
static float s_degc = 25.0f;

int bsp_sense_init(void)
{
    s_sense_inited = 1;
    return 0;
}

int bsp_sense_get_battery_voltage(float *volt)
{
    if (volt == 0) { return -1; }
    if (s_sense_inited == 0) { return -2; }
    *volt = s_volt;
    return 0;
}

int bsp_sense_get_battery_current(float *amp)
{
    if (amp == 0) { return -1; }
    if (s_sense_inited == 0) { return -2; }
    *amp = s_amp;
    return 0;
}

int bsp_sense_get_battery_temp(float *degc)
{
    if (degc == 0) { return -1; }
    if (s_sense_inited == 0) { return -2; }
    *degc = s_degc;
    return 0;
}

/* ------------------------------------------------------------- laser */
static int s_laser_on;

void bsp_laser_init(void)
{
    s_laser_on = 0;                    /* 上电默认关 */
}

int bsp_laser_set(int on)
{
    if (on != 0 && on != 1) { return -1; }
    s_laser_on = on;
    return 0;
}

int bsp_laser_is_on(void)
{
    return s_laser_on;
}

/* ------------------------------------------------ 给测试用的注入点 */
/* 只在这个文件里可见，用 extern 声明后可在测试 main 里调用 */
void stub_set_axes(float x, float y, float w) { s_axis_x = x; s_axis_y = y; s_axis_w = w; }
void stub_set_rc_alive(int alive) { s_rc_ok = alive; }
void stub_set_attitude(float yaw_deg, float pitch_deg) { s_yaw = yaw_deg; s_pitch = pitch_deg; }
float stub_get_duty(int ch) { return (ch >= 0 && ch < BSP_MOTOR_NUM) ? s_duty[ch] : -1.0f; }
uint32_t stub_get_ccr(int ch) { return (ch >= 0 && ch < BSP_SERVO_NUM) ? s_ccr[ch] : 0u; }

/* 新模块的读写口：让 D03 之后的测试能喂数据、查灯、查采样 */
int stub_get_led_status(void) { return s_led_status; }

void stub_get_led_rgb(uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (r != 0) { *r = s_rgb[0]; }
    if (g != 0) { *g = s_rgb[1]; }
    if (b != 0) { *b = s_rgb[2]; }
}

void stub_nf04_push(const uint8_t *data, uint8_t len)
{
    uint8_t n = len;
    uint8_t i;

    if (data == 0) { return; }
    if (n > (uint8_t)sizeof(s_nf04_rx)) { n = (uint8_t)sizeof(s_nf04_rx); }
    for (i = 0u; i < n; i++) {
        s_nf04_rx[i] = data[i];
    }
    s_nf04_rx_len = n;
    s_nf04_tick += 1u;
    s_nf04_last_rx = s_nf04_tick;
}

void stub_set_sense(float volt, float amp, float degc)
{
    s_volt = volt;
    s_amp  = amp;
    s_degc = degc;
}
