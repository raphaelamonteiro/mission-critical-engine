/**
 * @file ring_buffer.c
 * @brief Bounded circular FIFO buffer implementation.
 *
 * Uses modular index arithmetic over a fixed-size static array so that
 * enqueue/dequeue latency is strictly O(1) with zero dynamic allocation.
 */

#include "ring_buffer.h"

/* Reset indices and occupancy count to establish a deterministic empty state. */
void rb_init(RingBuffer *rb)
{
    if (rb == NULL)
    {
        return;
    }

    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
}

/* Defensive NULL check: treat an uninitialized pointer as full to prevent writes. */
bool rb_is_full(const RingBuffer *rb)
{
    if (rb == NULL)
    {
        return true;
    }
    return (rb->count == RING_BUFFER_CAPACITY);
}

/* Defensive NULL check: treat an uninitialized pointer as empty to prevent reads. */
bool rb_is_empty(const RingBuffer *rb)
{
    if (rb == NULL)
    {
        return true;
    }
    return (rb->count == 0);
}

/* Bounded insertion: rejects new packets when full rather than overwriting unconsumed data
 * or growing heap memory. Modular arithmetic wraps head cleanly within [0, CAPACITY - 1]. */
bool rb_push(RingBuffer *rb, const TelemetryPacket *pkt)
{
    if (rb == NULL || pkt == NULL || rb_is_full(rb))
    {
        return false;
    }

    rb->packets[rb->head] = *pkt;
    rb->head = (rb->head + 1) % RING_BUFFER_CAPACITY;
    rb->count++;

    return true;
}

/* Bounded extraction: copies the oldest frame to caller storage and advances tail circularly. */
bool rb_pop(RingBuffer *rb, TelemetryPacket *out_pkt)
{
    if (rb == NULL || out_pkt == NULL || rb_is_empty(rb))
    {
        return false;
    }

    *out_pkt = rb->packets[rb->tail];
    rb->tail = (rb->tail + 1) % RING_BUFFER_CAPACITY;
    rb->count--;

    return true;
}
