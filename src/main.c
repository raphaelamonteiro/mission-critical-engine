/**
 * @file main.c
 * @brief Mission Critical Engine entry point and FDIR telemetry pipeline.
 *
 * Orchestrates packet ingestion (synthetic DEMO or deterministic CSV REPLAY),
 * monotonic deadline checking, CRC32 integrity verification, sliding-window
 * deduplication, and bounded Ring Buffer / Dead-Letter Queue routing with
 * zero dynamic heap allocation.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <limits.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "config.h"
#include "telemetry.h"
#include "ring_buffer.h"
#include "fault_injector.h"
#include "integrity.h"
#include "idempotency.h"
#include "timeout.h"
#include "tui.h"
#include "file_reader.h"

/* Pause execution for the specified number of milliseconds.
 * Supports both Windows and POSIX systems. */
static void wait_ms(int ms)
{
    if (ms <= 0)
        return;

#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    usleep((useconds_t)ms * 1000U);
#endif
}

/* Parse a non-negative delay value from the command line. */
static bool parse_delay(const char *value, int *result)
{
    char *end = NULL;

    errno = 0;
    long parsed = strtol(value, &end, 10);

    if (errno != 0 || end == value || *end != '\0' ||
        parsed < 0 || parsed > INT_MAX)
    {
        return false;
    }

    *result = (int)parsed;
    return true;
}

int main(int argc, char *argv[])
{
    /* Execution Config */

    bool use_replay = false;
    const char *csv_file = NULL;

    uint32_t current_line = 0;

    /* Default delay between telemetry packets. */
    int delay_ms = 800;

    /* Supported arguments:
     * --replay data/telemetry_log.csv
     * --delay 800 */

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--replay") == 0)
        {
            if (i + 1 >= argc)
            {
                fprintf(stderr, "ERROR: Missing CSV file.\n");
                return EXIT_FAILURE;
            }

            use_replay = true;
            csv_file = argv[++i];
        }
        else if (strcmp(argv[i], "--delay") == 0)
        {
            if (i + 1 >= argc ||
                !parse_delay(argv[++i], &delay_ms))
            {
                fprintf(stderr, "ERROR: Invalid delay value.\n");
                return EXIT_FAILURE;
            }
        }
        else
        {
            fprintf(stderr, "ERROR: Unknown argument: %s\n", argv[i]);
            return EXIT_FAILURE;
        }
    }

    /* Module Initialization */

    fault_injector_init_with_seed(RANDOM_SEED);
    fault_injector_set_rate(FAULT_INJECTION_RATE);

    RingBuffer main_buffer;
    RingBuffer dlq;

    IdempotencyWindow idempotency;

    rb_init(&main_buffer);
    rb_init(&dlq);
    idempotency_init(&idempotency);

    /* Mission Counters */

    uint32_t received = 0;
    uint32_t processed = 0;
    uint32_t corrupted = 0;
    uint32_t timeouts = 0;
    uint32_t duplicates = 0;

    /* Dashboard Initialization */

    /* Initialize the terminal interface only once.
     * This prevents unnecessary terminal clearing and keeps the dashboard in a fixed position. */

    tui_init(use_replay ? "REPLAY" : "DEMO");

    tui_update(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    /* Main Telemetry Processing Loop */

    while (true)
    {
        TelemetryPacket pkt = {0};

        /* 1. Packet Reception */

        if (use_replay)
        {
            /* Read the next packet from the CSV file.
             * Stop processing when the file reaches EOF. */

            if (!read_telemetry_csv(
                    csv_file,
                    &pkt,
                    &current_line))
            {
                break;
            }
        }
        else
        {
            /* DEMO MODE: Generate synthetic telemetry packets. */

            pkt.seq_id = received;
            pkt.sensor_id = 42;
            pkt.timestamp_ms = timeout_get_current_ms();
            pkt.value = rand() % 100;

            /* Generate a valid CRC before fault injection. */
            pkt.crc32 = integrity_compute_crc32(
                &pkt,
                offsetof(TelemetryPacket, crc32));

            /* Artificially introduce packet corruption.
             * The integrity module will detect invalid CRCs. */

            fault_injector_corrupt(&pkt);
        }

        received++;

        /* 2. Packet Validation Pipeline */

        /* IMPORTANT:
        Replay mode preserves the CRC supplied by the CSV.
        Recalculating it here would potentially hide previously introduced packet corruption.
         */

        if (timeout_is_expired(pkt.timestamp_ms, TIMEOUT_MS))
        {
            /* Packet exceeded the allowed processing time. */

            timeouts++;

            rb_push(&dlq, &pkt);

            tui_log_dlq(pkt.seq_id, "TIMEOUT");
        }
        else if (!integrity_verify_packet(&pkt))
        {
            /* Packet failed CRC integrity validation. */

            corrupted++;

            rb_push(&dlq, &pkt);

            tui_log_dlq(pkt.seq_id, "CRC INVALID");
        }
        else if (idempotency_is_duplicate(
                     &idempotency,
                     pkt.seq_id))
        {
            /* Duplicate packets are discarded. */

            duplicates++;

            tui_log_dup(pkt.seq_id);
        }
        else
        {
            /* Packet passed all validation checks. */

            processed++;

            rb_push(&main_buffer, &pkt);

            tui_log_ok(pkt.seq_id);
        }

        /* 3. Consumer */

        /*
         * Remove a successfully queued packet
         * from the main processing buffer.
         */

        TelemetryPacket out;

        if (rb_pop(&main_buffer, &out))
        {
            /* Consumer processing can be implemented here.*/
        }

        /* 4. Dashboard Refresh */

        /* Refresh the existing dashboard without printing a new terminal screen for each packet.*/

        tui_update(
            received,
            processed,
            corrupted,
            timeouts,
            duplicates);

        /* 5. Processing Interval */

        wait_ms(delay_ms);
    }

    /* =========================================
       MISSION SHUTDOWN
       ========================================= */

    /*
     * Display the final mission report,
     * persist execution statistics,
     * and close the mission log.
     */

    tui_shutdown(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    return EXIT_SUCCESS;
}
