#include "file_reader.h"
#include <stdio.h>

bool read_telemetry_csv(const char *filename, TelemetryPacket *pkt, uint32_t *current_line)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        return false; /* Fallback: file not found */
    }

    char line[256];
    uint32_t line_idx = 0;
    bool found = false;

    /* Skip lines that have already been read */
    while (line_idx <= *current_line && fgets(line, sizeof(line), file))
    {
        line_idx++;
    }

    /* Process the line if the end of the file has not been reached */
    if (line_idx > *current_line)
    {
        uint32_t seq, sensor;
        unsigned long long ts; /* Use unsigned long long to read 64-bit values */
        int32_t val;

        /* %*s reads the 5th column (OK, DUPLICATE) and ignores it,
           since the engine will calculate the actual status */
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