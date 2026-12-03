[🇺🇸 English](ARCHITECTURE.md) | 🇧🇷 Português

# Arquitetura & Pipeline FDIR

## 1. Fluxo de Dados Ponta a Ponta

```text
[ Ingestão: DEMO (Sintético + Injetor de Falhas) | REPLAY (Arquivo CSV) ]
                                 │
                                 ▼
                  [ Estágio 1: Backpressure / Ring Buffer Cheio ]
                     ├── Buffer Cheio ────────► [ Rejeição Segura (REJECTED_FULL) ]
                     │
                     ▼
                  [ Estágio 2: Timeout Monotônico ]
                     ├── Expirado (> 500 ms) ─► [ Dead-Letter Queue (DLQ) ]
                     │
                     ▼
                  [ Estágio 3: Integridade CRC32 ]
                     ├── Checksum Divergente ─► [ Dead-Letter Queue (DLQ) ]
                     │
                     ▼
                  [ Estágio 4: Janela de Idempotência ]
                     ├── seq_id Duplicado ────► [ Descarte Seguro + Log ]
                     │
                     ▼
                  [ Estágio 5: Ring Buffer Principal ]
                     │
                     ├──► [ Consumidor (rb_pop) ]
                     └──► [ TUI TrueColor + Log Forense ]
```

---

## 2. FDIR (Detecção, Isolamento e Recuperação de Falhas)

Software de voo aeroespacial depende de **FDIR** em vez de lançamento de exceções (`try/catch`) para sobreviver a falhas de hardware e degradação de enlace:

1. **Detecção de Falhas (*Fault Detection*):**
   - **Temporal:** `timeout_is_expired()` compara o `timestamp_ms` contra um relógio monotônico (`CLOCK_MONOTONIC` / `GetTickCount64`), imune a saltos de NTP ou relógio do SO (e, no modo REPLAY, compara contra `max_timestamp_seen`).
   - **Estrutural / Nível de Bit:** `integrity_verify_packet()` recalcula o IEEE 802.3 CRC32 (`0xEDB88320`) sobre `offsetof(TelemetryPacket, crc32)` bytes para capturar *Single-Event Upsets* (SEUs).
   - **Semântica / Protocolo:** `idempotency_is_duplicate()` varre a `IdempotencyWindow` circular de 64 posições para detectar quadros `seq_id` retransmitidos.

2. **Isolamento de Falhas (*Fault Isolation*):**
   - Quadros corrompidos ou expirados são roteados para a **Dead-Letter Queue (`dlq`)**, uma instância fisicamente separada de `RingBuffer`.
   - Payloads inválidos nunca entram em `main_buffer` e nunca alcançam o consumidor final.

3. **Recuperação (*Recovery / Graceful Degradation*):**
   - Pacotes duplicados são descartados com segurança sem poluir a DLQ.
   - Sob saturação do buffer principal (backpressure), novos quadros são rejeitados de forma controlada (`REJECTED_FULL`) sem corromper dados já enfileirados.
   - O pipeline continua operando deterministicamente com zero crashes, zero alocações em heap e trilha forense completa em `logs/mission-<PID>-<TIMESTAMP>.log`.

---

## 3. Design de Memória Limitada (Zero Heap)

- **`RingBuffer` (`RING_BUFFER_CAPACITY = 64`):** Utiliza um array contíguo pré-alocado com cursores modulares `head` e `tail`. Tanto `rb_push()` quanto `rb_pop()` executam em tempo $O(1)$ estrito.
- **`TelemetryPacket` (24 bytes):** Verificado em tempo de compilação com `_Static_assert` em C11 para `sizeof(TelemetryPacket)` e `offsetof(TelemetryPacket, crc32)`.
- **Histórico Forense de Eventos (`EVENT_HISTORY_SIZE = 5`):** Mantido em array estático dentro de `tui.c` com `memmove` — sem listas ligadas ou `malloc`.
