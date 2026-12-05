# 🛰️ Mission Critical Engine

<div align="center">

![Standard: C11](https://img.shields.io/badge/C11-ISO%2FIEC%209899%3A2011-8B5CF6.svg?style=flat-square&logo=c&logoColor=white)
![Allocation: Zero Dynamic Heap](<https://img.shields.io/badge/Memory-Zero%20Heap%20(No%20malloc)-6366F1.svg?style=flat-square>)
![Platform: Cross-Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows%20%7C%20macOS-60A5FA.svg?style=flat-square)
![License: MIT](https://img.shields.io/badge/License-MIT-A78BFA.svg?style=flat-square)

![DevFest 2026](https://img.shields.io/badge/DevFest-2026-6366F1.svg?style=flat-square)

**A high-resilience space telemetry engine in pure C11 demonstrating FDIR (Fault Detection, Isolation, and Recovery) without dynamic heap allocation or `try/catch` blocks.**

*Developed as the practical demonstration for the talk:* <br>
**🎤 Além do Try/Catch: Como projetar software resiliente para o mundo real?** <br>
DevFest 2026 · São José dos Campos · Community Track

</div>

---

<p align="center">
<a href="./README.md"> 🇺🇸 English | <a href="./README.pt-BR.md">🇧🇷 Português</a>
</p>

---

## 🌌 The Real-World Problem: Deutsch's Fallacies & Deep Space Telemetry

In 1994, **Peter Deutsch** formulated the _Fallacies of Distributed Computing_—assumptions that software engineers routinely make at their peril:

1. **The network is reliable** — Cosmic rays cause Single-Event Upsets (SEU) that flip bits in transit.
2. **Latency is zero** — Electromagnetic propagation delays make telemetry frames stale before they arrive.
3. **Bandwidth is infinite** — Unreliable links trigger retransmissions and duplicate packets.
4. **The topology doesn't change** — Ground stations must degrade gracefully when links drop or degrade.

In high-level runtimes, developers often wrap fragile I/O in `try/catch` blocks and allocate objects freely on the Heap. In safety-critical aerospace systems (governed by **MISRA-C**, **DO-178C**, and **NASA JPL's Power of 10**), an uncaught exception, stack unwinding overhead, or `malloc` heap fragmentation can cause irreversible mission loss.

**Mission Critical Engine** solves these challenges at the architectural level in **pure C11**:

- **Zero Dynamic Heap Allocation:** All buffers and windows are statically sized at compile time.
- **Mathematical Verification:** Every frame is validated with IEEE 802.3 CRC32 before its payload is trusted.
- **Deterministic Bounds:** Strict $O(1)$ circular queuing and bounded sliding-window deduplication.
- **Forensic Auditability:** Every mission run generates an immutable timestamped log (`logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`) alongside a real-time ANSI TrueColor TUI.

---

## 🏛️ System Architecture

```text
   [ SATELLITE LINK (DEMO) ]          [ RECORDED LOG (REPLAY) ]
   (Synthetic + SEU XOR Flip)         (data/telemetry_log.csv)
               │                                  │
               └────────────────┬─────────────────┘
                                ▼
             ┌──────────────────────────────────────┐
             │  1. Monotonic Deadline / Timeout     │
             │     (CLOCK_MONOTONIC / GetTickCount) │
             └──────────────────┬───────────────────┘
                                │
                 ├──( Expired > 500 ms )──► [ Dead-Letter Queue (DLQ) ]
                 │                                       ▲
             ┌───▼──────────────────────────────────┐    │
             │  2. Integrity Check (CRC32)          │    │
             │     Polynomial 0xEDB88320            │    │
             └───┬──────────────────────────────────┘    │
                 │                                       │
                 ├──( Checksum Mismatch )────────────────┘
                 │
             ┌───▼──────────────────────────────────┐
             │  3. Idempotency Sliding Window       │
             │     Circular History (64 seq_ids)    │
             └───┬──────────────────────────────────┘
                 │
                 ├──( Duplicate seq_id )──► [ Safe Discard ]
                 │
             ┌───▼──────────────────────────────────┐
             │  4. Circular Ring Buffer (Zero Heap) │
             │     O(1) Static FIFO (64 slots)      │
             └───┬──────────────────────────────────┘
                 │
                 ├──► [ Mission Consumer ]
                 └──► [ ANSI TrueColor TUI + logs/mission-<PID>-<TIMESTAMP>.log ]
```

---

## 🛡️ The 4 Pillars of Resilience

| Pillar                      | Mechanism                                            | Critical Guarantee                                                                                        |
| :-------------------------- | :--------------------------------------------------- | :-------------------------------------------------------------------------------------------------------- |
| **1. Fault Isolation**      | Static `RingBuffer` + `Dead-Letter Queue`            | Zero `malloc`/`free`, $O(1)$ bounded latency, poisoned frames never reach the consumer.                   |
| **2. Data Integrity**       | IEEE 802.3 `CRC32` (`0xEDB88320`) + `_Static_assert` | Detects single-bit cosmic ray upsets before payload fields are read; ABI layout verified at compile time. |
| **3. Idempotency**          | Circular `IdempotencyWindow` (64 slots)              | Neutralizes radio-link retransmissions; guarantees at-most-once state transitions.                        |
| **4. Graceful Degradation** | Monotonic `timeout_is_expired()`                     | Immune to NTP/wall-clock jumps; stale frames are quarantined in the DLQ without halting execution.        |

---

## 🚀 Compilation

Built with **ISO C11** and strict compiler warnings enabled (`-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion`).

### Prerequisites

- `gcc` (C11-compliant: GCC on Linux/macOS or MinGW-w64 on Windows)
- `make` (GNU Make)

```bash
# Clean previous build artifacts and compile with strict flags
make clean && make
```

---

## 🎮 Running the Engine

The binary supports two primary execution modes via command-line arguments:

### 1. Live Synthetic Chaos (`DEMO` mode)

Generates continuous telemetry frames with deterministic PRNG fault injection (`RANDOM_SEED = 0xC0FFEE`, `FAULT_INJECTION_RATE = 20%`):

```bash
# Default run (800ms delay between frames)
./build/engine

# Faster live demo pacing
./build/engine --delay 300
```

### 2. Deterministic CSV Replay (`REPLAY` mode)

Replays pre-recorded telemetry frames from disk (preserving original timestamps and CRC behavior without synthetic corruption):

```bash
# Standard telemetry replay
./build/engine --replay data/telemetry_log.csv --delay 400

# Edge-case telemetry replay
./build/engine --replay data/telemetry_log_edge.csv --delay 400
```

### 3. Using `Makefile` Targets

```bash
make run
make run ARGS="--replay data/telemetry_log.csv --delay 400"
```

---

## 📋 Forensic Audit Log (`logs/mission-<PID>-<TIMESTAMP>.log`)

Every execution automatically creates an immutable, line-buffered (`fflush`) mission log inside `logs/` using the format `logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`:

- Records `MISSION ID`, `PROCESS ID`, and `EXECUTION MODE` (`DEMO` or `REPLAY`).
- Appends timestamped `[OK]`, `[DLQ]`, and `[DUP]` events in real time.
- Writes the final `MISSION EXECUTION REPORT` summary (`Received`, `Processed`, `Corrupted`, `Timeouts`, `Duplicates`) on shutdown.

---

## 📂 Project Structure

```text
mission-critical-engine/
├── data/                   # Pre-recorded CSV telemetry logs for deterministic replay
├── docs/                   # Architecture, C11 concepts, and stage demo script
├── include/                # Module headers with MISRA/NASA-style contracts
├── logs/                   # Generated forensic audit logs (mission-<PID>-<TS>.log)
├── src/                    # C11 implementation (zero heap allocation)
├── CHANGELOG.md            # Version history
├── LICENSE                 # MIT License
└── Makefile                # Incremental build with automatic .d header dependencies
```

# 🎬 Project Demo

See the Mission Critical Engine in action, simulating a satellite ground station receiving telemetry under unreliable network conditions.

Watch the engine handle:

* Normal telemetry processing.
* Packet retransmissions and duplicate detection.
* CRC32 corruption detection and isolation.
* Buffer saturation and backpressure.
* Mission execution logs and final report.

<img width="1920" height="1020" alt="mission-demo - Copia - Trim" src="https://github.com/user-attachments/assets/b1159394-0c8a-4c74-8794-03e9eb39baf2" />


<p align="center">
<a href="docs/mission-demo.mp4">▶ Watch Full Demonstration (MP4)</a>
</p>

---

## 📄 License

Distributed under the **MIT License**. See [LICENSE](LICENSE) for details.
