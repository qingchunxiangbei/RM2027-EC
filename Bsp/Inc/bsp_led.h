#ifndef BSP_LED_H
#define BSP_LED_H

#include <stdint.h>

/* Two controllable lamps on the board, don't mix them up:
 *   LED5   single-color status LED, PC13, active HIGH (R35 1K to GND)
 *   U59    WS2812b, PC14, 5V_1 supply, single-wire 24-bit, sent in G,R,B order
 *   (LED1..LED4 are power indicators on 3.3V / 5V_1 / 5V_2 / 7.4V, hard-wired, not here)
 */

/** @brief Initialize both LEDs, both OFF.
 *  @note  Call this first, before any other function in this file.
 */
void bsp_led_init(void);

/** @brief Turn LED5 (PC13, active HIGH) on or off.
 *  @param on  1 = on, 0 = off.
 *  @note  Single color, on/off only; blinking is the caller's job
 *         (toggle it from the 20 ms task).
 */
void bsp_led_status(int on);

/** @brief Store the WS2812b color, do NOT send it out yet.
 *  @param r  red   0..255
 *  @param g  green 0..255
 *  @param b  blue  0..255
 *  @note  Human order (r,g,b), the driver reorders to G,R,B internally.
 *         Memory write only, no pin access, safe to call from any task.
 */
void bsp_led_set_rgb(uint8_t r, uint8_t g, uint8_t b);

/** @brief Send the stored color to the WS2812b (24 bits, ~800 kHz, no interrupts).
 *  @note  Call at >= 50 Hz (every 20 ms). Sends all-off if set_rgb was never called.
 */
void bsp_led_refresh(void);

#endif /* BSP_LED_H */
