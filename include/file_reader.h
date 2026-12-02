/**
 * @file file_reader.h
 * @brief Deterministic CSV telemetry replay reader.
 *
 * Streams pre-recorded telemetry frames from disk one record at a time into
 * a caller-owned TelemetryPacket without allocating heap memory.
 */

#ifndef FILE_READER_H
#define FILE_READER_H

#include <stdbool.h>
#include <stdint.h>
#include "telemetry.h"

/* Reads the record at *current_line from filename into pkt and advances *current_line.
 * Returns false on EOF, file open failure, or malformed record. */
bool read_telemetry_csv(const char *filename, TelemetryPacket *pkt, uint32_t *current_line);

#endif /* FILE_READER_H */
