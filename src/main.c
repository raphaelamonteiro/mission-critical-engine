#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stddef.h>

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

int main(int argc, char *argv[])
{
    bool use_replay = false;
    const char *csv_file = NULL;
    int delay_ms = 800;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--replay") == 0 && i + 1 < argc)
        {
            use_replay = true;
            csv_file = argv[++i];
        }
        else if (strcmp(argv[i], "--delay") == 0 && i + 1 < argc)
        {
            delay_ms = atoi(argv[++i]);
            if (delay_ms < 0)
                delay_ms = 0;
        }
    }

    fault_injector_init_with_seed(RANDOM_SEED);
    fault_injector_set_rate(FAULT_INJECTION_RATE);

    RingBuffer main_buffer;
    RingBuffer dlq;
    IdempotencyWindow idempotency;

    rb_init(&main_buffer);
    rb_init(&dlq);
    idempotency_init(&idempotency);

    uint32_t received = 0;
    uint32_t processed = 0;
    uint32_t corrupted = 0;
    uint32_t timeouts = 0;
    uint32_t duplicates = 0;
    uint32_t rejected_full = 0;

    /* FIX 3: Open file ONCE */
    FILE *csv_handle = NULL;
    if (use_replay)
    {
        csv_handle = fopen(csv_file, "r");
        if (!csv_handle)
        {
            fprintf(stderr, "ERROR: Could not open %s\n", csv_file);
            return 1;
        }
    }

    tui_init(use_replay ? "REPLAY (CSV)" : "DEMO (RANDOM)");
    tui_update(received, processed, corrupted, timeouts, duplicates);

    uint64_t max_timestamp_seen = 0; /* Used to compute timeout in CSV replay mode */

    while (1)
    {
        TelemetryPacket pkt = {0};

        if (use_replay)
        {
            if (!read_telemetry_csv(csv_handle, &pkt))
            {
                break; /* EOF */
            }
        }
        else
        {
            pkt.seq_id = received;
            pkt.sensor_id = 42;
            pkt.timestamp_ms = timeout_get_current_ms();
            pkt.value = rand() % 100;
        }

        received++;

        /* FIX 1: Timeout logic for CSV replay */
        bool is_timeout = false;
        if (use_replay)
        {
            if (pkt.timestamp_ms > max_timestamp_seen)
            {
                max_timestamp_seen = pkt.timestamp_ms;
            }
            /* If current packet is more than 500ms behind the max seen timestamp, treat as timeout */
            if (max_timestamp_seen - pkt.timestamp_ms > TIMEOUT_MS)
            {
                is_timeout = true;
            }
        }
        else
        {
            is_timeout = timeout_is_expired(pkt.timestamp_ms, TIMEOUT_MS);
        }

        pkt.crc32 = integrity_compute_crc32(&pkt, offsetof(TelemetryPacket, crc32));
        bool hit_by_ray = fault_injector_corrupt(&pkt);

        /* FIX 2: Check if buffer is full BEFORE idempotency */
        if (rb_is_full(&main_buffer))
        {
            rejected_full++;
            tui_log_dlq(pkt.seq_id, "REJECTED_FULL");
        }
        else if (is_timeout)
        {
            timeouts++;
            if (!rb_push(&dlq, &pkt))
                printf("DLQ OVERFLOW\n");
            tui_log_dlq(pkt.seq_id, "TIMEOUT");
        }
        else if (!integrity_verify_packet(&pkt))
        {
            corrupted++;
            if (!rb_push(&dlq, &pkt))
                printf("DLQ OVERFLOW\n");
            tui_log_dlq(pkt.seq_id, hit_by_ray ? "CRC (COSMIC RAY)" : "CRC INVALID");
        }
        else if (idempotency_is_duplicate(&idempotency, pkt.seq_id))
        {
            duplicates++;
            tui_log_dup(pkt.seq_id);
        }
        else
        {
            processed++;
            rb_push(&main_buffer, &pkt);
            tui_log_ok(pkt.seq_id);
        }

        /* Slow Consumer (Backpressure) */
        if (received % 20 == 0)
        {
            TelemetryPacket out;
            rb_pop(&main_buffer, &out);
        }

        tui_update(received, processed, corrupted, timeouts, duplicates);
        wait_ms(delay_ms);
    }

    if (csv_handle)
    {
        fclose(csv_handle);
        csv_handle = NULL;
    }

    printf("\n[TOTAL] Packets rejected by Backpressure: %u\n", rejected_full);
    tui_shutdown(received, processed, corrupted, timeouts, duplicates);
    return EXIT_SUCCESS;
}
