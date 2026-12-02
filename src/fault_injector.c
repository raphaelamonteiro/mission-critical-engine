/**
 * @file fault_injector.c
 * @brief Deterministic cosmic-ray fault injection implementation.
 *
 * Simulates Single-Event Upsets (SEU) by flipping a single bit in the packet
 * payload using a seeded PRNG so fault scenarios are repeatable.
 */

#include "fault_injector.h"
#include <stdlib.h>

/* Module-private fault probability percentage [0, 100]. */
static uint32_t s_fault_rate = FAULT_INJECTION_RATE;

/* Initializes fault injection using the compile-time deterministic seed. */
void fault_injector_init(void)
{
    fault_injector_init_with_seed(RANDOM_SEED);
}

/* Seeds the standard PRNG and resets the injection rate to the default threshold. */
void fault_injector_init_with_seed(uint32_t seed)
{
    srand(seed);
    s_fault_rate = FAULT_INJECTION_RATE;
}

/* Clamps fault injection probability to [0, 100] to prevent invalid percentages. */
void fault_injector_set_rate(uint32_t rate_pct)
{
    s_fault_rate = (rate_pct > 100) ? 100 : rate_pct;
}

/* Returns the active corruption probability percentage. */
uint32_t fault_injector_get_rate(void)
{
    return s_fault_rate;
}

/* Mutates the least-significant bit of pkt->value with probability s_fault_rate%. */
bool fault_injector_corrupt(TelemetryPacket *pkt)
{
    if (pkt == NULL || s_fault_rate == 0)
    {
        return false;
    }

    /* Uniform roll in [0, 99]. */
    unsigned int roll = (unsigned int)(rand() % 100);

    if (roll < s_fault_rate)
    {
        /* Simulate a Single-Event Upset (SEU) bit-flip via bitwise XOR. */
        pkt->value ^= 1;
        return true;
    }

    return false;
}
