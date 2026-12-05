<div align="center">

# 🛰️ Mission Critical Engine

![Standard: C11](https://img.shields.io/badge/C11-ISO%2FIEC%209899%3A2011-8B5CF6.svg?style=flat-square&logo=c&logoColor=white)
![Allocation: Zero Dynamic Heap](<https://img.shields.io/badge/Memory-Zero%20Heap%20Pipeline%20(No%20malloc)-6366F1.svg?style=flat-square>)
![Platform: Cross-Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows%20%7C%20macOS-60A5FA.svg?style=flat-square)
![License: MIT](https://img.shields.io/badge/License-MIT-A78BFA.svg?style=flat-square)
![DevFest 2026](https://img.shields.io/badge/DevFest-2026-6366F1.svg?style=flat-square)

**A space telemetry processing simulator in pure C11 demonstrating FDIR (Fault Detection, Isolation, and Recovery) concepts, static memory bounds, and deterministic error handling without `try/catch` blocks.**

*Practical demonstration for the talk:*<br>
**🎤 "Beyond Try/Catch: Designing Resilient Software for the Real World"**<br>
*(Portuguese: "Além do Try/Catch: Como projetar software resiliente para o mundo real?")*<br>
DevFest 2026 · São José dos Campos · Community Track

<p>
  <a href="./README.md">🇺🇸 English</a> | <a href="./README.pt-BR.md">🇧🇷 Português</a>
</p>

</div>

---

## 📑 Table of Contents

- [The Real-World Problem: Deutsch's Fallacies & Space Telemetry](#-the-real-world-problem-deutschs-fallacies--space-telemetry)
- [System Architecture](#-system-architecture)
- [The 4 Pillars of Resilience](#-the-4-pillars-of-resilience)
- [Compilation & Execution](#-compilation--execution)
- [Forensic Execution Logs](#-forensic-execution-logs)
- [Mission Demonstration](#-mission-demonstration)
- [Project Structure](#-project-structure)
- [Known Limitations & Scope](#-known-limitations--scope)
- [Documentation Index](#-documentation-index)
- [License](#-license)

---

## 🌌 The Real-World Problem: Deutsch's Fallacies & Space Telemetry

In 1994, **Peter Deutsch** formulated the *Fallacies of Distributed Computing*—assumptions that software systems routinely break under real-world conditions:

1. **The network is reliable** — Cosmic rays cause Single-Event Upsets (SEUs) that flip bits in transit.
2. **Latency is zero** — Propagation and queuing delays make telemetry frames stale before processing.
3. **Bandwidth is infinite** — Unreliable links trigger retransmissions, duplicate frames, and consumer saturation.
4. **The topology doesn't change** — Ground stations must degrade gracefully when links drop or degrade.

In high-level runtimes, developers often wrap I/O in `try/catch` blocks and allocate objects freely on the heap. In safety-critical aerospace software (inspired by **MISRA-C**, **DO-178C**, and **NASA JPL's Power of 10**), unhandled exceptions, stack unwinding overhead, or `malloc` heap fragmentation can compromise system determinism.

**Mission Critical Engine** explores these challenges in **ISO C11**:

- **Zero Heap Allocation in the Telemetry Pipeline:** Core data structures (`RingBuffer`, `IdempotencyWindow`, `TelemetryPacket`, and TUI event history) are statically sized at compile time.
- **CRC32 Data Integrity:** Every frame is verified with IEEE 802.3 CRC32 (`0xEDB88320`) before its payload is accepted.
- **Bounded Queuing & Backpressure:** Fixed-capacity $O(1)$ circular buffers and a bounded 64-slot sliding-window deduplicator.
- **Forensic Auditability:** Each run writes a timestamped, line-buffered execution log (`logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`) alongside a real-time ANSI TrueColor Terminal User Interface (TUI).

---

## 🏛️ System Architecture

The ingestion loop in `src/main.c` routes each incoming `TelemetryPacket` (24 bytes, verified at compile time with `_Static_assert`) through an ordered FDIR pipeline:

```text
   [ SATELLITE LINK (DEMO) ]          [ RECORDED CSV (REPLAY) ]
   (Synthetic Packets)                (data/telemetry_log.csv)
               │                                  │
               └────────────────┬─────────────────┘
                                ▼
              ┌───────────────────────────────────┐
              │  CRC32 Compute + SEU Fault        │
              │  Injector (20% bit-flip rate)     │
              └─────────────────┬─────────────────┘
                                ▼
              ┌───────────────────────────────────┐
              │  1. Backpressure Check            │
              │     rb_is_full(&main_buffer)      │
              └─────────────────┬─────────────────┘
                                ├──( Full: 64 slots )───► [ Log: REJECTED_FULL ]
                                ▼
              ┌───────────────────────────────────┐
              │  2. Timeout / Monotonic Deadline  │
              │     (> 500 ms threshold)          │
              └─────────────────┬─────────────────┘
                                ├──( Expired )──────────► [ Dead-Letter Queue (dlq) ]
                                ▼
              ┌───────────────────────────────────┐
              │  3. Integrity Check (CRC32)       │
              │     Polynomial 0xEDB88320         │
              └─────────────────┬─────────────────┘
                                ├──( Mismatch )─────────► [ Dead-Letter Queue (dlq) ]
                                ▼
              ┌───────────────────────────────────┐
              │  4. Idempotency Sliding Window    │
              │     64-slot Circular History      │
              └─────────────────┬─────────────────┘
                                ├──( Duplicate seq_id )─► [ Safe Discard + Log ]
                                ▼
              ┌───────────────────────────────────┐
              │  5. Main Ring Buffer (FIFO)       │
              │     O(1) Static Array (64 slots)  │
              └─────────────────┬─────────────────┘
                                │
                                ├──► [ Slow Consumer (rb_pop every 20 packets) ]
                                └──► [ ANSI TrueColor TUI + Forensic Log ]
```

---

## 🛡️ The 4 Pillars of Resilience

| Pillar | Implementation | Behavior & Guarantee |
| :--- | :--- | :--- |
| **1. Data Integrity** | IEEE 802.3 `CRC32` (`0xEDB88320`) in `integrity.c` + `_Static_assert` in `telemetry.h` | Computes bit-by-bit CRC32 over the first 20 bytes (`offsetof(TelemetryPacket, crc32)`). Detects payload bit-flips before processing; packet size (24 bytes) and field layout are enforced at compile time. |
| **2. Flow Control** | Static `RingBuffer` (`RING_BUFFER_CAPACITY = 64`) + `rb_is_full()` backpressure check | Provides $O(1)$ circular FIFO enqueue/dequeue without dynamic allocation. A simulated slow consumer drains 1 frame every 20 received packets (`received % 20 == 0`); when full, new frames are rejected with `REJECTED_FULL`. |
| **3. Fault Containment** | Separate `dlq` `RingBuffer` + `IdempotencyWindow` (`IDEMPOTENCY_WINDOW = 64`) | Corrupted and timed-out frames are isolated in `dlq` so poisoned payloads never enter `main_buffer`. Duplicate `seq_id` values within the 64-slot window are discarded, providing bounded *at-most-once* acceptance. |
| **4. Operational Continuity** | Monotonic clocks (`timeout.c`) + ANSI TrueColor TUI & forensic logger (`tui.c`) | Uses `CLOCK_MONOTONIC` (POSIX/MinGW) or `GetTickCount64()` (MSVC Windows) to avoid wall-clock/NTP jumps. Stale, corrupted, or duplicate frames are contained without crashing or halting the loop. |

---

## 🚀 Compilation & Execution

Built with **ISO C11** and strict compiler warnings (`-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g -O2`).

### Prerequisites

- `gcc` (C11-compliant: GCC on Linux/macOS or MinGW-w64 on Windows)
- `make` (GNU Make)

### Build

```bash
# Clean previous build artifacts and compile
make clean && make
```

The compiled executable is placed at `build/engine` (or `build/engine.exe` on Windows).

### Execution Modes

The binary supports two modes via command-line arguments (`--replay <csv_file>` and `--delay <ms>`, where `--delay` defaults to `800` ms):

#### 1. Live Synthetic Simulation (`DEMO (RANDOM)` mode)

Generates synthetic telemetry frames (`seq_id` incrementing from `0`, `sensor_id = 42`) with deterministic PRNG fault injection (`RANDOM_SEED = 0xC0FFEE`, `FAULT_INJECTION_RATE = 20%`):

```bash
# Default run (800 ms delay between frames)
./build/engine

# Faster pacing for live demonstrations
./build/engine --delay 300
```

#### 2. Deterministic CSV Replay (`REPLAY (CSV)` mode)

Reads pre-recorded frames (`seq_id,sensor_id,timestamp_ms,value,status`) from disk. Note that in the current implementation, `fault_injector_corrupt()` (20% SEU bit-flip rate) also runs during replay, and timeouts are detected when `max_timestamp_seen - pkt.timestamp_ms > 500` ms:

```bash
# Standard telemetry replay (105 frames)
./build/engine --replay data/telemetry_log.csv --delay 400

# Edge-case telemetry replay (out-of-order timestamps, duplicates, backpressure)
./build/engine --replay data/telemetry_log_edge.csv --delay 400
```

Available datasets in `data/`: `telemetry_log.csv`, `telemetry_log_edge.csv`, `telemetry_log_v1.csv`, and `telemetry_log_v2.csv`.

#### 3. Using `Makefile` Targets

```bash
make run
make run ARGS="--replay data/telemetry_log.csv --delay 400"
make help
```

---

## 📋 Forensic Execution Logs

Every run creates a line-buffered (`fflush`) log file in `logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`:

- **Session Header:** Records `MISSION ID` (`MCE-<PID>`), `PROCESS ID`, and `EXECUTION MODE` (`DEMO (RANDOM)` or `REPLAY (CSV)`).
- **Real-Time Events:** Logs timestamped `[OK]`, `[DLQ]` (`REJECTED_FULL`, `TIMEOUT`, `CRC (COSMIC RAY)`, `CRC INVALID`), and `[DUP]` events.
- **Final Report:** Writes `MISSION EXECUTION REPORT` with `Received`, `Processed`, `Corrupted`, `Timeouts`, and `Duplicates` counters on shutdown.

Example from `logs/mission-05744-20261204-234607.log`:

```text
[2026-12-04 23:46:07] ============================================================
[2026-12-04 23:46:07]           MISSION CONTROL // OPERATIONS LOG
[2026-12-04 23:46:07] ============================================================
[2026-12-04 23:46:07] MISSION ID: MCE-05744
[2026-12-04 23:46:07] PROCESS ID: 5744
[2026-12-04 23:46:07] EXECUTION MODE: REPLAY (CSV)
[2026-12-04 23:46:07] ------------------------------------------------------------
[2026-12-04 23:46:07] MISSION SESSION INITIALIZED
[2026-12-04 23:46:07] ------------------------------------------------------------
[2026-12-04 23:46:07] [DLQ] Packet 1 isolated: CRC (COSMIC RAY)
[2026-12-04 23:46:08] [OK] Packet 2 processed successfully
...
[2026-12-04 23:46:25] [DLQ] Packet 14 isolated: TIMEOUT
[2026-12-04 23:46:28] [DUP] Packet 18 discarded
...
[2026-12-04 23:47:23] [DLQ] Packet 86 isolated: REJECTED_FULL
[2026-12-04 23:47:36] ============================================================
[2026-12-04 23:47:36]               MISSION EXECUTION REPORT
[2026-12-04 23:47:36] ============================================================
[2026-12-04 23:47:36] Received: 105 | Processed: 69 | Corrupted: 13 | Timeouts: 7 | Duplicates: 3
[2026-12-04 23:47:36] MISSION STATUS: COMPLETED
[2026-12-04 23:47:36] END OF TRANSMISSION
[2026-12-04 23:47:36] ============================================================
```

---

## 🎬 Mission Demonstration

See the Mission Critical Engine in action simulating a ground station receiving telemetry under unreliable link conditions:

- Normal telemetry ingestion and processing (`[OK]`)
- Retransmissions and duplicate detection (`[DUP]`)
- CRC32 cosmic-ray corruption isolation (`[DLQ]`)
- Ring buffer saturation and backpressure (`REJECTED_FULL`)
- Real-time ANSI TrueColor TUI and forensic execution report

<p align="center">
  <a href="docs/mission-demo.mp4">
    <img src="https://github.com/user-attachments/assets/b1159394-0c8a-4c74-8794-03e9eb39baf2" alt="Mission Critical Engine Demonstration" width="85%">
  </a>
</p>

<p align="center">
  <a href="docs/mission-demo.mp4">▶ Watch Full Demonstration (MP4)</a>
</p>

---

## 📂 Project Structure

```text
mission-critical-engine/
├── data/                   # Pre-recorded CSV datasets for deterministic replay
├── docs/                   # Architecture, C11 concepts, and stage demo guides
├── include/                # Module headers and compile-time contracts
├── logs/                   # Generated forensic logs (mission-<PID>-<TS>.log)
├── src/                    # Pure C11 implementation
├── CHANGELOG.md            # Version history
├── LICENSE                 # MIT License
└── Makefile                # Incremental build with automatic .d dependencies
```

---

## ⚠️ Known Limitations & Scope

This project is an **educational and conference demonstration** of resilience patterns—not a production-grade FDIR system or NASA/JPL-certified flight software:

- **Zero Heap Allocation Scope:** The telemetry pipeline (`RingBuffer`, `IdempotencyWindow`, `TelemetryPacket`, and TUI event history) uses zero dynamic heap allocation (`malloc`/`free`). However, standard C `FILE*` streams (`fopen`) are used at the application boundary to read CSV files and write forensic logs.
- **Bounded At-Most-Once Semantics:** `IdempotencyWindow` tracks the last 64 accepted `seq_id` values (`IDEMPOTENCY_WINDOW = 64`), so it does not provide global *exactly-once* delivery guarantees.
- **Timeout Behavior by Mode:** In `REPLAY` mode, timeouts compare each frame's `timestamp_ms` against `max_timestamp_seen` (`> 500` ms). In `DEMO` mode, `pkt.timestamp_ms` is sampled immediately before `timeout_is_expired()`, so timeouts only trigger in `DEMO` mode if execution stalls for more than 500 ms.
- **Fault Injection in Replay:** `fault_injector_corrupt()` runs in both `DEMO` and `REPLAY` modes at the configured 20% rate.
- **DLQ Capacity & Backpressure:** `config.h` defines `DLQ_CAPACITY` as `16`, while `dlq` in `main.c` is instantiated as a `RingBuffer` (`64` slots). Frames rejected due to backpressure (`REJECTED_FULL`) are logged and counted in `rejected_full` rather than pushed into `dlq`.

---

## 📚 Documentation Index

- [Architecture & FDIR Pipeline](docs/ARCHITECTURE.md) ([PT-BR](docs/ARCHITECTURE.pt-BR.md))
- [C11 & Safety-Critical Concepts](docs/C_CONCEPTS.md) ([PT-BR](docs/C_CONCEPTS.pt-BR.md))
- [Stage Demo Script](docs/DEMO.md) ([PT-BR](docs/DEMO.pt-BR.md))
- [Telemetry Log Reference](docs/TELEMETRY_LOG.md)
- [Changelog](CHANGELOG.md)

---

## 📄 License

Distributed under the **MIT License**. See [LICENSE](LICENSE) for details.
