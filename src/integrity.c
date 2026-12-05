/**
 * @file integrity.c
 * @brief IEEE 802.3 CRC32 checksum calculation and telemetry frame verification.
 *
 * Implements bit-by-bit polynomial division (0xEDB88320, reflected) with zero
 * lookup-table heap overhead to detect single-bit upsets and payload corruption.
 */

#include "integrity.h"
#include <stddef.h>

/* Computes the standard reflected CRC32 checksum (polynomial 0xEDB88320). */
uint32_t integrity_compute_crc32(const void *data, size_t len)
{
    if (data == NULL || len == 0)
    {
        return 0;
    }

    /* Treat raw memory as an unsigned byte stream for portable bitwise processing. */
    const uint8_t *bytes = (const uint8_t *)data;

    /* Standard CRC32 initial seed (all bits set) to detect leading zero-byte errors. */
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < len; i++)
    {
        /* Fold current byte into the least-significant 8 bits of the shift register. */
        crc ^= bytes[i];

        /* Perform modulo-2 polynomial division across all 8 bits (constant-iteration loop). */
        for (int j = 0; j < 8; j++)
        {
            /* When LSB is 1, shift right and apply reflected generator polynomial. */
            if (crc & 1)
            {
                crc = (crc >> 1) ^ 0xEDB88320;
            }
            else
            {
                crc = crc >> 1;
            }
        }
    }

    /* Final bitwise inversion per IEEE 802.3 specification. */
    return ~crc;
}

/* Verifies packet integrity before any payload field is trusted
by the pipeline. */
bool integrity_verify_packet(const TelemetryPacket *pkt)
{
    if (pkt == NULL)
    {
        return false;
    }

    /* Compute CRC over all bytes preceding crc32 using offsetof
    to avoid magic numbers. */
    uint32_t expected = integrity_compute_crc32(pkt, offsetof(TelemetryPacket, crc32));

    /* Constant-logic equality check against transmitted checksum. */
    return (expected == pkt->crc32);
}
