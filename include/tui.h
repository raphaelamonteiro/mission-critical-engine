/* Terminal User Interface Module */
/* Renders a real-time dashboard using ANSI TrueColor codes. */

#ifndef TUI_H
#define TUI_H

#include <stdint.h>

void tui_init(const char *scenario_name);

void tui_update(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates);

void tui_log_ok(uint32_t seq_id);
void tui_log_dlq(uint32_t seq_id, const char *reason);
void tui_log_dup(uint32_t seq_id);

void tui_shutdown(
    uint32_t received,
    uint32_t processed,
    uint32_t corrupted,
    uint32_t timeouts,
    uint32_t duplicates);

#endif /* TUI_H */
