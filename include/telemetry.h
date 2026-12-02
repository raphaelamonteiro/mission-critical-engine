/* Telemetry Frame Processing */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>
#include <stddef.h>

typedef enum
{
    PKT_OK,
    PKT_CORRUPTED,
    PKT_DUPLICATE,
    PKT_TIMEOUT,
    PKT_INVALID
} PacketStatus;

typedef struct
{
    uint32_t seq_id;       /* Monotonic sequence number, used for deduplication. */
    uint32_t sensor_id;    /* Originating sensor identifier. */
    uint64_t timestamp_ms; /* Sensor-side generation time (ms). */
    int32_t value;         /* Sensor reading; can be negative. */
    uint32_t crc32;        /* Checksum over the first 20 bytes. */
} TelemetryPacket;

/* The structure size is now 24 bytes due to uint64_t alignment. */
_Static_assert(sizeof(TelemetryPacket) == 24, "TelemetryPacket must be exactly 24 bytes");
_Static_assert(offsetof(TelemetryPacket, crc32) == 20, "crc32 must reside at offset 20");

#endif /* TELEMETRY_H */