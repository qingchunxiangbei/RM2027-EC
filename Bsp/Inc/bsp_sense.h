#ifndef BSP_SENSE_H
#define BSP_SENSE_H

#include <stdint.h>

/** @note  v-sense : PA4 (33K/10K divider, x4.3)
 *  @note  i-sense : PA5 (INA181A3, 1 mOhm, 100 mV/A, ~33 A full scale)
 *  @note  NTC     : PF4 (board temperature)
 *  @note  Current is TOTAL only (AT8236 ISEN all grounded), there is no per-wheel sense.
 */

/** @brief Initialize the sensor hardware.
 *  @return 0 on success, -1 on failure (ADC start or calibration failed).
 */
int bsp_sense_init(void);

/** @brief Get the battery voltage.
 *  @param volt Output: voltage in volts.
 *  @return 0 on success, -1 if volt is NULL, -2 if not initialized.
 */
int bsp_sense_get_battery_voltage(float *volt);

/** @brief Get the total battery current.
 *  @param amp Output: current in amperes, positive = discharging (about 0..33 A).
 *  @return 0 on success, -1 if amp is NULL, -2 if not initialized.
 */
int bsp_sense_get_battery_current(float *amp);

/** @brief Get the temperature from the NTC (sits on the main board, not necessarily on the battery).
 *  @param degc Output: temperature in degrees Celsius.
 *  @return 0 on success, -1 if degc is NULL, -2 if not initialized.
 */
int bsp_sense_get_battery_temp(float *degc);

#endif /* BSP_SENSE_H */
