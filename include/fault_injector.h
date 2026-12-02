/**
 * @file fault_injector.h
 * @brief Deterministic chaos engineering module simulating cosmic ray bit-flips.
 *
 * Injects controlled Single-Event Upsets (SEU) into telemetry frames using a
 * fixed PRNG seed so resilience behavior is repeatable during verification and demos.
 */

#ifndef FAULT_INJECTOR_H
#define FAULT_INJECTOR_H

#include <stdbool.h>
#include <stdint.h>
#include "telemetry.h"
#include "config.h"

/* Initializes the PRNG with the default compile-time seed (RANDOM_SEED). */
void fault_injector_init(void);

/* Initializes the PRNG with an explicit caller-supplied seed. */
void fault_injector_init_with_seed(uint32_t seed);

/* Configures the packet corruption probability (clamped to 0..100 percent). */
void fault_injector_set_rate(uint32_t rate_pct);

/* Returns the currently configured corruption probability (0..100). */
uint32_t fault_injector_get_rate(void);

/* Attempts to corrupt a packet payload via single-bit XOR (simulates a cosmic ray).
 * Returns true if the packet was mutated, false if it survived intact. */
bool fault_injector_corrupt(TelemetryPacket *pkt);

#endif /* FAULT_INJECTOR_H */
