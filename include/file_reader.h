/**
 * @file file_reader.h
 * @brief Deterministic CSV telemetry replay reader.
 *
 * Streams pre-recorded telemetry frames from disk one record at a time into
 * a caller-owned TelemetryPacket without allocating heap memory.
 */

#ifndef FILE_READER_H
#define FILE_READER_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "telemetry.h"

/* Reads the next telemetry record from an open CSV stream into pkt.
 * Returns false on EOF, NULL handle, or malformed record. */
bool read_telemetry_csv(FILE *file, TelemetryPacket *pkt);

#endif /* FILE_READER_H */
