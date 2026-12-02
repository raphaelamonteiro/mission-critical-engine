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
    uint32_t current_line = 0;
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

    tui_init(use_replay ? "REPLAY (CSV)" : "DEMO (RANDOM)");
    tui_update(received, processed, corrupted, timeouts, duplicates);

    while (1)
    {
        TelemetryPacket pkt = {0};

        if (use_replay)
        {
            if (!read_telemetry_csv(csv_file, &pkt, &current_line))
            {
                break;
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

        /* 1. Transmissor sela o pacote com CRC */
        pkt.crc32 = integrity_compute_crc32(&pkt, offsetof(TelemetryPacket, crc32));

        /* 2. O Caos ataca (Agora funciona no Replay também!) */
        bool hit_by_ray = fault_injector_corrupt(&pkt);

        /* 3. PIPELINE RESILIENTE (Checando todos os retornos - NASA Power of 10) */
        if (timeout_is_expired(pkt.timestamp_ms, TIMEOUT_MS))
        {
            timeouts++;
            if (!rb_push(&dlq, &pkt))
            {
                // Se a DLQ encher, contamos como perda silenciosa (mas tratada)
                printf("DLQ OVERFLOW\n");
            }
            tui_log_dlq(pkt.seq_id, "TIMEOUT");
        }
        else if (!integrity_verify_packet(&pkt))
        {
            corrupted++;
            if (!rb_push(&dlq, &pkt))
            {
                printf("DLQ OVERFLOW\n");
            }
            tui_log_dlq(pkt.seq_id, hit_by_ray ? "CRC (RAIO COSMICO)" : "CRC INVALIDO");
        }
        else if (idempotency_is_duplicate(&idempotency, pkt.seq_id))
        {
            duplicates++;
            tui_log_dup(pkt.seq_id);
        }
        else
        {
            processed++;
            if (!rb_push(&main_buffer, &pkt))
            {
                // BACKPRESSURE! O buffer encheu e rejeitou o pacote
                tui_log_dlq(pkt.seq_id, "REJECTED_FULL");
            }
            else
            {
                tui_log_ok(pkt.seq_id);
            }
        }

        /* 4. CONSUMIDOR LENTO: Só esvazia o buffer a cada 20 pacotes */
        /* Isso força o Ring Buffer a encher e mostra o Backpressure */
        if (received % 20 == 0)
        {
            TelemetryPacket out;
            if (rb_pop(&main_buffer, &out))
            {
                /* Pacote consumido */
            }
        }

        tui_update(received, processed, corrupted, timeouts, duplicates);
        wait_ms(delay_ms);
    }

    tui_shutdown(received, processed, corrupted, timeouts, duplicates);
    return EXIT_SUCCESS;
}