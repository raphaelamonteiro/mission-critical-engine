/**
 * @file integrity.h
 * @brief Mathematical data integrity verification via IEEE 802.3 CRC32.
 *
 * Detects single-bit upsets (cosmic rays) and burst errors in telemetry frames
 * before any payload data is consumed by downstream mission logic.
 */

#ifndef INTEGRITY_H
#define INTEGRITY_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "telemetry.h"

/* Computes the standard CRC32 checksum over an arbitrary byte range. */
uint32_t integrity_compute_crc32(const void *data, size_t len);

/* Validates a telemetry packet by comparing its stored crc32 against a fresh computation. */
bool integrity_verify_packet(const TelemetryPacket *pkt);

#endif /* INTEGRITY_H */
