🇺🇸 English | [🇧🇷 Português](ARCHITECTURE.pt-BR.md)

# Architecture & FDIR Pipeline

## 1. End-to-End Telemetry Data Flow

```text
[ Ingestion: DEMO (Synthetic + Fault Injector) | REPLAY (CSV File) ]
                                 │
                                 ▼
                  [ Stage 1: Monotonic Timeout ]
                     ├── Expired (> 500 ms) ──► [ Dead-Letter Queue (DLQ) ]
                     │
                     ▼
                  [ Stage 2: CRC32 Integrity ]
                     ├── Checksum Mismatch ───► [ Dead-Letter Queue (DLQ) ]
                     │
                     ▼
                  [ Stage 3: Idempotency Window ]
                     ├── Duplicate seq_id ────► [ Safe Discard + Log ]
                     │
                     ▼
                  [ Stage 4: Main Ring Buffer ]
                     │
                     ├──► [ Consumer (rb_pop) ]
                     └──► [ TrueColor TUI + Forensic Log ]
```

---

## 2. FDIR (Fault Detection, Isolation, and Recovery)

Aerospace flight software relies on **FDIR** rather than exception throwing (`try/catch`) to survive hardware upsets and link degradation:

1. **Fault Detection:**
   - **Temporal:** `timeout_is_expired()` compares packet `timestamp_ms` against a monotonic clock (`CLOCK_MONOTONIC` / `GetTickCount64`), immune to NTP or OS clock jumps.
   - **Structural / Bit-level:** `integrity_verify_packet()` recomputes IEEE 802.3 CRC32 (`0xEDB88320`) over `offsetof(TelemetryPacket, crc32)` bytes to catch Single-Event Upsets (SEUs).
   - **Semantic / Protocol:** `idempotency_is_duplicate()` scans the 64-slot circular `IdempotencyWindow` to detect retransmitted `seq_id` frames.

2. **Fault Isolation:**
   - Corrupted or expired frames are routed to the **Dead-Letter Queue (`dlq`)**, a physically separate `RingBuffer` instance.
   - Poisoned payloads never enter `main_buffer` and never reach the downstream consumer.

3. **Recovery (Graceful Degradation):**
   - Duplicate packets are safely discarded without polluting the DLQ.
   - The pipeline continues processing subsequent frames deterministically with zero crashes, zero heap allocations, and a full forensic audit trail in `logs/mission-<PID>-<TIMESTAMP>.log`.

---

## 3. Bounded Memory Design (Zero Heap)

- **`RingBuffer` (`RING_BUFFER_CAPACITY = 64`):** Uses a pre-allocated contiguous array with modular `head` and `tail` cursors. Both `rb_push()` and `rb_pop()` execute in strict $O(1)$ time.
- **`TelemetryPacket` (24 bytes):** Verified at compile time using C11 `_Static_assert` on both `sizeof(TelemetryPacket)` and `offsetof(TelemetryPacket, crc32)`.
- **Forensic Event History (`EVENT_HISTORY_SIZE = 5`):** Maintained in a fixed static array inside `tui.c` using `memmove`—no linked lists or `malloc`.
