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

/*
 * Aguarda o intervalo definido entre os pacotes.
 * Windows utiliza Sleep em milissegundos.
 */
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
    /* =========================================
       CONFIGURAÇÃO DA EXECUÇÃO
       ========================================= */

    bool use_replay = false;
    const char *csv_file = NULL;

    uint32_t current_line = 0;

    // Intervalo padrão entre pacotes: 800 ms.
    int delay_ms = 800;

    /*
     * Leitura dos argumentos:
     *
     * --replay arquivo.csv
     * --delay 800
     */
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

    // Replay precisa de um arquivo CSV válido.
    if (use_replay && csv_file == NULL)
    {
        fprintf(stderr, "ERROR: Missing CSV file.\n");
        return EXIT_FAILURE;
    }

    /* =========================================
       INICIALIZAÇÃO DOS MÓDULOS
       ========================================= */

    fault_injector_init_with_seed(RANDOM_SEED);
    fault_injector_set_rate(FAULT_INJECTION_RATE);

    RingBuffer main_buffer;
    RingBuffer dlq;

    IdempotencyWindow idempotency;

    rb_init(&main_buffer);
    rb_init(&dlq);

    idempotency_init(&idempotency);

    /* =========================================
       CONTADORES DA MISSÃO
       ========================================= */

    uint32_t received = 0;
    uint32_t processed = 0;
    uint32_t corrupted = 0;
    uint32_t timeouts = 0;
    uint32_t duplicates = 0;

    /* =========================================
       INICIALIZAÇÃO DO DASHBOARD
       ========================================= */

    /*
     * IMPORTANTE:
     *
     * Inicializamos a interface APENAS UMA VEZ.
     *
     * Não coloque tui_init() dentro do while.
     * Isso evita limpar e reinicializar a interface
     * a cada pacote.
     */
    tui_init(use_replay ? "REPLAY" : "DEMO");

    /*
     * Primeira renderização.
     * O dashboard permanece na mesma posição.
     */
    tui_update(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    /* =========================================
       LOOP PRINCIPAL DE TELEMETRIA
       ========================================= */

    while (1)
    {
        TelemetryPacket pkt = {0};

        /* -------------------------------------
           1. RECEBIMENTO DO PACOTE
           ------------------------------------- */

        if (use_replay)
        {
            /*
             * Lê o próximo pacote do CSV.
             * Quando o arquivo termina, encerra o loop.
             */
            if (!read_telemetry_csv(csv_file, &pkt, &current_line))
            {
                break;
            }
        }
        else
        {
            /*
             * Modo DEMO:
             * Gera pacotes continuamente.
             */
            pkt.seq_id = received;
            pkt.sensor_id = 42;
            pkt.timestamp_ms = timeout_get_current_ms();
            pkt.value = rand() % 100;
        }

        received++;

        /* -------------------------------------
           2. INTEGRIDADE E FALHAS
           ------------------------------------- */

        pkt.crc32 = integrity_compute_crc32(
            &pkt,
            offsetof(TelemetryPacket, crc32));

        if (!use_replay)
        {
            fault_injector_corrupt(&pkt);
        }

        /* -------------------------------------
           3. PROCESSAMENTO DO PIPELINE
           ------------------------------------- */

        if (timeout_is_expired(pkt.timestamp_ms, TIMEOUT_MS))
        {
            timeouts++;

            rb_push(&dlq, &pkt);

            tui_log_dlq(pkt.seq_id, "TIMEOUT");
        }
        else if (!integrity_verify_packet(&pkt))
        {
            corrupted++;

            rb_push(&dlq, &pkt);

            tui_log_dlq(pkt.seq_id, "CRC INVALIDO");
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

        /* -------------------------------------
           4. CONSUMIDOR
           ------------------------------------- */

        TelemetryPacket out;

        if (rb_pop(&main_buffer, &out))
        {
            /*
             * Pacote removido do buffer principal.
             * Aqui pode entrar o processamento do consumidor.
             */
        }

        /* -------------------------------------
           5. ATUALIZAÇÃO DO DASHBOARD
           ------------------------------------- */

        /*
         * Atualiza os valores na mesma área do terminal.
         *
         * Não utiliza printf para cada pacote.
         * A função tui_update() é responsável por
         * redesenhar o dashboard.
         */
        tui_update(
            received,
            processed,
            corrupted,
            timeouts,
            duplicates);

        /* -------------------------------------
           6. INTERVALO ENTRE PACOTES
           ------------------------------------- */

        wait_ms(delay_ms);
    }

    /* =========================================
       FINALIZAÇÃO DA MISSÃO
       ========================================= */

    /*
     * Exibe os valores finais e fecha o arquivo
     * logs/mission-log.txt.
     */
    tui_shutdown(
        received,
        processed,
        corrupted,
        timeouts,
        duplicates);

    return EXIT_SUCCESS;
}