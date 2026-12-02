/**
 * @file file_reader.c
 * @brief Deterministic CSV telemetry replay reader implementation.
 *
 * Parses pre-recorded telemetry frames line-by-line into fixed stack buffers
 * without dynamic memory allocation, enabling repeatable offline replay.
 */

#include "file_reader.h"
#include <stdio.h>

/* Opens filename, seeks to *current_line, and parses a single TelemetryPacket.
 * Keeps no persistent FILE* state across calls to avoid leaked descriptors on early exit. */
bool read_telemetry_csv(const char *filename, TelemetryPacket *pkt, uint32_t *current_line)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        return false; /* Graceful fallback when replay file is missing or unreadable */
    }

    char line[256];
    uint32_t line_idx = 0;
    bool found = false;

    /* Advance past records already consumed in previous loop iterations. */
    while (line_idx <= *current_line && fgets(line, sizeof(line), file))
    {
        line_idx++;
    }

    /* Parse the target record if EOF was not reached before *current_line. */
    if (line_idx > *current_line)
    {
        uint32_t seq, sensor;
        unsigned long long ts; /* Wide temporary to parse 64-bit millisecond timestamps */
        int32_t val;

        /* %*s consumes and discards the optional 5th status column because the
         * engine computes authoritative packet status dynamically. */
        if (sscanf(line, "%u,%u,%llu,%d,%*s", &seq, &sensor, &ts, &val) == 4)
        {
            pkt->seq_id = seq;
            pkt->sensor_id = sensor;
            pkt->timestamp_ms = (uint64_t)ts;
            pkt->value = val;
            (*current_line)++;
            found = true;
        }
    }

    fclose(file);
    return found;
}
