/**
 * @file idempotency.h
 * @brief Sliding-window deduplication module for telemetry sequence IDs.
 *
 * Prevents duplicate command or telemetry processing caused by radio-link
 * retransmissions without requiring unbounded hash tables or heap allocation.
 */

#ifndef IDEMPOTENCY_H
#define IDEMPOTENCY_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h" /* Provides IDEMPOTENCY_WINDOW capacity */

typedef struct
{
    uint32_t seen_ids[IDEMPOTENCY_WINDOW]; /* Circular history of accepted seq_id values */
    size_t head;                           /* Next overwrite position in the sliding window */
} IdempotencyWindow;

/* Initializes all sliding-window slots to the empty sentinel value (0xFFFFFFFF). */
void idempotency_init(IdempotencyWindow *iw);

/* Checks whether seq_id was recently seen within the sliding window.
 * If NEW: records seq_id at head, advances head circularly, and returns false.
 * If DUPLICATE: leaves window unchanged and returns true. */
bool idempotency_is_duplicate(IdempotencyWindow *iw, uint32_t seq_id);

#endif /* IDEMPOTENCY_H */
