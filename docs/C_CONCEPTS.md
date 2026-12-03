🇺🇸 English | [🇧🇷 Português](C_CONCEPTS.pt-BR.md)

# C11 Concepts & The 4 Pillars of Resilience

This guide maps the C11 language constructs used in **Mission Critical Engine** directly to the 4 pillars of resilient systems presented in **"Além do Try/Catch"**.

---

## 1. Compile-Time Contracts (`_Static_assert`, `offsetof`, Fixed-Width Types)
- **Where:** `include/telemetry.h`, `include/integrity.h`
- **Constructs:** `uint32_t`, `uint64_t`, `int32_t`, `_Static_assert`, `offsetof(TelemetryPacket, crc32)`
- **Resilience Connection (Pillar 2 — Data Integrity):**
  In safety-critical C, we never assume `int` is 32 bits or that a struct has no compiler padding. `_Static_assert` fails the build immediately if `TelemetryPacket` deviates from 24 bytes or if `crc32` moves from offset 20. Errors caught at compile time can never crash a spacecraft in orbit.

---

## 2. Modular Arithmetic (`%`) & Static Arrays
- **Where:** `src/ring_buffer.c`, `src/idempotency.c`
- **Constructs:** `rb->head = (rb->head + 1) % RING_BUFFER_CAPACITY;`
- **Resilience Connection (Pillar 1 — Fault Isolation & Zero Heap):**
  Instead of `malloc`/`free` or linked lists, a fixed array combined with `%` wraps cursors circularly in $O(1)$ time. Memory usage is 100% known at compile time—eliminating heap fragmentation and out-of-memory failures.

---

## 3. Bitwise Operators (`^`, `>>`, `&`, `~`)
- **Where:** `src/integrity.c`, `src/fault_injector.c`
- **Constructs:** `pkt->value ^= 1;` (SEU simulation) and `(crc >> 1) ^ 0xEDB88320;` (CRC32 polynomial division)
- **Resilience Connection (Pillar 2 — Data Integrity):**
  Bitwise operations verify every byte mathematically before any business logic trusts the frame. A single-bit cosmic ray upset is caught deterministically instead of causing silent data corruption.

---

## 4. Pointers, `const`-Correctness & Explicit Returns
- **Where:** `include/ring_buffer.h`, `src/ring_buffer.c`, `src/file_reader.c`
- **Constructs:** `bool rb_push(RingBuffer *rb, const TelemetryPacket *pkt);`
- **Resilience Connection (Pillar 1 & Pillar 4 — Graceful Degradation):**
  Passing `const TelemetryPacket *` avoids unnecessary struct copies while guaranteeing the producer's packet is not mutated. Every public function checks for `NULL` pointers and returns an explicit `bool` instead of throwing exceptions or dereferencing invalid memory.

---

## 5. Monotonic Clocks & Unsigned Arithmetic Guards
- **Where:** `src/timeout.c`
- **Constructs:** `clock_gettime(CLOCK_MONOTONIC, &ts)` / `GetTickCount64()` and `if (current_time < start_time) return false;`
- **Resilience Connection (Pillar 4 — Graceful Degradation):**
  Wall-clock time can jump backward during NTP sync. Monotonic clocks only move forward, and the explicit underflow guard prevents `uint64_t` wrap-around when comparing timestamps.
