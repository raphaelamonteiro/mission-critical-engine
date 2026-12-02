/**
 * @file timeout.h
 * @brief Monotonic deadline verification module.
 *
 * Uses a monotonic hardware/OS clock rather than wall-clock time so that NTP
 * adjustments or system time jumps cannot cause false timeouts or infinite hangs.
 */

#ifndef TIMEOUT_H
#define TIMEOUT_H

#include <stdint.h>
#include <stdbool.h>

/* Returns the current monotonic timestamp in milliseconds. */
uint64_t timeout_get_current_ms(void);

/* Returns true if elapsed monotonic time since start_time exceeds timeout_ms. */
bool timeout_is_expired(uint64_t start_time, uint32_t timeout_ms);

#endif /* TIMEOUT_H */
