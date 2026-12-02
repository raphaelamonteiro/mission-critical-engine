# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/).

## [1.0.0] - 2026-12-02

### Added
- Deterministic CSV telemetry replay module (`include/file_reader.h`, `src/file_reader.c`) supporting `--replay <csv>` and `--delay <ms>` CLI options.
- Sample telemetry datasets (`data/telemetry_log.csv`, `data/telemetry_log_edge.csv`) for reproducible demonstrations.
- Real-time flicker-free ANSI TrueColor TUI (`include/tui.h`, `src/tui.c`) with Purple Nebula palette and rolling 5-event history.
- Immutable forensic audit logging to `logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log` with per-event `fflush` persistence and final mission report.
- Sliding-window idempotency module (`include/idempotency.h`, `src/idempotency.c`) preventing duplicate packet processing.
- Monotonic deadline verification (`include/timeout.h`, `src/timeout.c`) using `CLOCK_MONOTONIC` / `GetTickCount64`.
- IEEE 802.3 CRC32 integrity verification (`include/integrity.h`, `src/integrity.c`) and compile-time `TelemetryPacket` layout checks via C11 `_Static_assert`.
- Bounded `O(1)` circular `RingBuffer` (`include/ring_buffer.h`, `src/ring_buffer.c`) and Dead-Letter Queue isolation with zero dynamic heap allocation.
- Deterministic cosmic-ray fault injector (`include/fault_injector.h`, `src/fault_injector.c`) seeded with `0xC0FFEE`.
- Incremental `Makefile` with automatic `.d` header dependency generation and strict flags (`-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion`).
- Complete documentation suite (`README.md`, `docs/ARCHITECTURE.md`, `docs/C_CONCEPTS.md`, `docs/DEMO.md`).
