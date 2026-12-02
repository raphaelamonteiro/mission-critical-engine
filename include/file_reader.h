#ifndef FILE_READER_H
#define FILE_READER_H

#include <stdbool.h>
#include <stdint.h>
#include "telemetry.h"

/*
 * Reads the next line from the CSV file and fills the telemetry packet.
 * Returns false if the end of the file is reached or an error occurs.
 */
bool read_telemetry_csv(const char *filename, TelemetryPacket *pkt, uint32_t *current_line);

#endif /* FILE_READER_H */