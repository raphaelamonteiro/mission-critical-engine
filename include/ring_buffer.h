/**
 * @file ring_buffer.h
 * @brief Bounded circular FIFO buffer (Ring Buffer) interface.
 *
 * Provides O(1) deterministic enqueue and dequeue operations over a statically
 * allocated array. Zero dynamic memory allocation (no malloc/free) eliminates
 * heap fragmentation, OOM crashes, and non-deterministic latency.
 */

#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "config.h"
#include "telemetry.h"

typedef struct
{
    TelemetryPacket packets[RING_BUFFER_CAPACITY]; /* Pre-allocated contiguous storage */
    size_t head;                                   /* Producer write cursor */
    size_t tail;                                   /* Consumer read cursor */
    size_t count;                                  /* Current occupancy count */
} RingBuffer;

/* Initializes cursor indices and occupancy count to zero. */
void rb_init(RingBuffer *rb);

/* Returns true if the buffer has reached RING_BUFFER_CAPACITY (or rb is NULL). */
bool rb_is_full(const RingBuffer *rb);

/* Returns true if the buffer contains zero packets (or rb is NULL). */
bool rb_is_empty(const RingBuffer *rb);

/* Enqueues a packet by copying into the static slot; returns false if full or NULL. */
bool rb_push(RingBuffer *rb, const TelemetryPacket *pkt);

/* Dequeues the oldest packet into out_pkt; returns false if empty or NULL. */
bool rb_pop(RingBuffer *rb, TelemetryPacket *out_pkt);

#endif /* RING_BUFFER_H */
