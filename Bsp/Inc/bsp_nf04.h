#ifndef BSP_NF04_H
#define BSP_NF04_H

#include <stdint.h>

/** @note  This layer only moves RAW bytes. Frame layout, CRC and stick scaling
 *         are proto.c's job (D03) -- do not parse here.
 */

/** @brief Initialize the NF-04 hardware.
 *  @return 0 on success, -1 on failure.
 */
int bsp_nf04_init(void);

/** @brief Read one packet of raw bytes from the NF-04 (non-blocking).
 *  @param buf  output buffer
 *  @param len  in : capacity of buf (bytes)
 *              out: bytes received this call (0 = nothing pending)
 *  @return 0 on success (check *len), -1 on bad arguments.
 */
int bsp_nf04_read(uint8_t *buf, uint8_t *len);

/** @brief Send data to the NF-04.
 *  @param buf Buffer containing the data to send.
 *  @param len Number of bytes to send.
 *  @return 0 on success, -1 on failure.
 */
int bsp_nf04_send(const uint8_t *buf, uint8_t len);

/** @brief Get the timestamp of the last received message.
 *  @return Timestamp in milliseconds, 0 if nothing received yet.
 */
uint32_t bsp_nf04_last_rx_ms(void);

#endif /* BSP_NF04_H */
