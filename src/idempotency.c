/**
 * @file idempotency.c
 * @brief Sliding-window deduplication implementation.
 *
 * Tracks recently accepted sequence IDs in a fixed-size circular array to
 * guarantee at-most-once processing semantics without dynamic memory allocation.
 */

#include "idempotency.h"
#include <stddef.h>

/* Populates the window with the empty sentinel (0xFFFFFFFF) so no uninitialized
 * stack garbage can falsely match an incoming sequence ID. */
void idempotency_init(IdempotencyWindow *iw)
{
    if (iw == NULL)
    {
        return;
    }

    for (size_t i = 0; i < IDEMPOTENCY_WINDOW; i++)
    {
        iw->seen_ids[i] = 0xFFFFFFFF;
    }
    iw->head = 0;
}

/* Bounded linear scan over IDEMPOTENCY_WINDOW: deterministic
O(W) upper bound with zero heap allocations or hash-collision
worst cases. */
bool idempotency_is_duplicate(IdempotencyWindow *iw, uint32_t seq_id)
{
    if (iw == NULL)
    {
        return false;
    }

    /* 1. Scan active sliding window for an existing sequence ID match. */
    for (size_t i = 0; i < IDEMPOTENCY_WINDOW; i++)
    {
        if (iw->seen_ids[i] == seq_id)
        {
            return true; /* Duplicate detected: reject without
            mutating window state. */
        }
    }

    /* 2. Unseen ID: record at the oldest slot (head). */
    iw->seen_ids[iw->head] = seq_id;

    /* 3. Advance head circularly via modulo arithmetic
    to evict the oldest entry. */
    iw->head = (iw->head + 1) % IDEMPOTENCY_WINDOW;

    return false; /* Novel packet accepted. */
}
