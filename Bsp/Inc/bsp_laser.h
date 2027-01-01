#ifndef BSP_LASER_H
#define BSP_LASER_H

#include <stdint.h>

/** @note  Laser control pin is PC2.
 *  @note  Powers up OFF; on ESTOP / fault the App must call bsp_laser_set(0).
 */

/** @brief Initialize the laser hardware, laser OFF.
 *  @note  void: only drives one GPIO, there is no failure to report.
 */
void bsp_laser_init(void);

/** @brief Turn the laser on or off.
 *  @param on 1 to turn on, 0 to turn off.
 *  @return 0 on success, -1 if on is neither 0 nor 1.
 */
int bsp_laser_set(int on);

/** @brief Check whether the laser is currently on.
 *  @return 1 if on, 0 if off (reading back a stored state cannot fail).
 */
int bsp_laser_is_on(void);

#endif /* BSP_LASER_H */
