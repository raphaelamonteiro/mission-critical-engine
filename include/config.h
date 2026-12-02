/**
 * @file config.h
 * @brief Compile-time configuration constants for the ground station telemetry pipeline.
 *
 * Centralizes all static capacity bounds, timing thresholds, and deterministic
 * simulation parameters. All capacities are fixed at compile time to enforce
 * zero dynamic heap allocation (MISRA-C:2012 Rule 21.3 / NASA Power of 10 Rule 3).
 */

#ifndef CONFIG_H
#define CONFIG_H

/* Ring buffer capacity: number of telemetry frames held in the "parking orbit"
 * between the radio receiver and the processor. Must be a power of 2 to keep
 * modular wrap-around deterministic and cache-friendly. */
#define RING_BUFFER_CAPACITY 64

/* Dead-Letter Queue (DLQ) capacity: frames that fail integrity, time out, or
 * are rejected are isolated here for forensic inspection instead of being dropped. */
#define DLQ_CAPACITY 16

/* Maximum time (ms) a frame may spend in transit before being considered
 * stale ("lost in space") and routed to the Dead-Letter Queue. */
#define TIMEOUT_MS 500

/* Sliding window size of recent sequence IDs retained for duplicate detection.
 * Matches RING_BUFFER_CAPACITY so no frame outlives its deduplication record. */
#define IDEMPOTENCY_WINDOW 64

/* Default percentage (0-100) of synthetic frames corrupted by the fault
 * injector in DEMO mode. Tuned for clear visibility during live demonstrations. */
#define FAULT_INJECTION_RATE 20u

/* Fixed PRNG seed to guarantee deterministic, reproducible fault patterns
 * across live stage demonstrations and regression runs. */
#define RANDOM_SEED 0xC0FFEEu

/* Default stage animation delay between frames (ms). */
#define DEFAULT_STAGE_DELAY_MS 400

/* Default total simulation frames. */
#define DEFAULT_SIMULATION_PACKETS 30

#endif /* CONFIG_H */
