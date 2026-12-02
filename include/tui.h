/**
 * @file tui.h
 * @brief Real-time ANSI TrueColor Terminal User Interface and forensic logger.
 *
 * Renders a flicker-free mission control dashboard and persists an immutable
 * timestamped audit trail to logs/mission-<PID>-<TIMESTAMP>.log.
 */

#ifndef TUI_H
#define TUI_H

#include <stdint.h>

/* Initializes ANSI color support, clears the screen, and opens the mission log file. */
void tui_init(const char *scenario_name);

/* Refreshes the in-place telemetry counters and recent event history on stdout. */
void tui_update(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates);

/* Records a nominal packet acceptance event in the TUI and mission log. */
void tui_log_ok(uint32_t seq_id);

/* Records a Dead-Letter Queue isolation event with its failure reason. */
void tui_log_dlq(uint32_t seq_id, const char *reason);

/* Records a duplicate packet discard event triggered by idempotency control. */
void tui_log_dup(uint32_t seq_id);

/* Finalizes the mission report, flushes and closes the audit log, and restores cursor. */
void tui_shutdown(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates);

#endif /* TUI_H */
