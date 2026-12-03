/**
 * @file file_reader.c
 * @brief Deterministic CSV telemetry replay reader implementation.
 *
 * Parses pre-recorded telemetry frames line-by-line into fixed stack buffers
 * without dynamic memory allocation, enabling repeatable offline replay.
 */

#include "file_reader.h"
#include <stdio.h>

bool read_telemetry_csv(FILE *file, TelemetryPacket *pkt)
{
    if (file == NULL)
        return false;

    char line[256];
    while (fgets(line, sizeof(line), file))
    {
        uint32_t seq, sensor;
        unsigned long long ts;
        int32_t val;

        /* %*s ignores the 5th column (expected status) */
        if (sscanf(line, "%u,%u,%llu,%d,%*s", &seq, &sensor, &ts, &val) == 4)
        {
            pkt->seq_id = seq;
            pkt->sensor_id = sensor;
            pkt->timestamp_ms = (uint64_t)ts;
            pkt->value = val;
            return true;
        }
    }
    return false; /* EOF or malformed line */
}
