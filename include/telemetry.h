/**
 * @file telemetry.h
 * @brief Telemetry frame data contract and processing status definitions.
 *
 * Defines the fixed-layout binary structure of a spacecraft telemetry packet
 * and enforces exact size and field offset invariants at compile time via
 * C11 _Static_assert to prevent silent ABI or padding mismatches.
 */

#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stddef.h>

/* Explicit processing outcomes replacing exception-based error handling. */
typedef enum
{
    PKT_OK,
    PKT_CORRUPTED,
    PKT_DUPLICATE,
    PKT_TIMEOUT,
    PKT_INVALID
} PacketStatus;

/* Fixed-size telemetry frame transmitted over the space-to-ground link. */
typedef struct
{
    uint32_t seq_id;       /* Monotonic sequence number used for deduplication. */
    uint32_t sensor_id;    /* Originating onboard sensor identifier. */
    uint64_t timestamp_ms; /* Sensor-side generation timestamp (milliseconds). */
    int32_t value;         /* Signed sensor reading (e.g., thermal/attitude data). */
    uint32_t crc32;        /* CRC32 checksum computed over the preceding 20 bytes. */
} TelemetryPacket;

/* Compile-time layout verification: 24 bytes total due to 8-byte uint64_t alignment. */
_Static_assert(sizeof(TelemetryPacket) == 24, "TelemetryPacket must be exactly 24 bytes");
_Static_assert(offsetof(TelemetryPacket, crc32) == 20, "crc32 must reside at offset 20");

#endif /* TELEMETRY_H */
