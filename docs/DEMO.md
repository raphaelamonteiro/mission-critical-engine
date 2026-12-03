🇺🇸 English | [🇧🇷 Português](DEMO.pt-BR.md)

# Video & Stage Demo Script (`DEMO.md`)

## 1. Pre-Flight Build Check
Run a clean build with all strict C11 flags before recording or stepping on stage:

```bash
make clean && make
```

Confirm zero warnings and zero errors.

---

## 2. Launching the Deterministic Replay Demo
Execute the engine in `REPLAY` mode using the recorded telemetry CSV:

```bash
./build/engine --replay data/telemetry_log.csv --delay 400
```

*(For live synthetic chaos without a CSV file, run `./build/engine --delay 800`.)*

---

## 3. What to Highlight on the TrueColor TUI
As the dashboard updates in-place (no terminal flicker), walk the audience through each visual element:

1. **Header (`MISSION CONTROL / DEEP SPACE NETWORK`):**
   - Displays the active `SCENARIO: REPLAY` (or `DEMO`) in lavender.
2. **Live Counters (`MISSION STATUS`):**
   - `RECEIVED` (white): Total frames ingested from the CSV stream.
   - `PROCESSED` (neon green): Frames that passed Timeout, CRC32, and Idempotency.
   - `CORRUPTED` (alert red): Frames isolated in the Dead-Letter Queue due to CRC mismatch.
   - `TIMEOUTS` (yellow): Stale frames isolated in the DLQ after exceeding `TIMEOUT_MS` (500 ms).
   - `DUPLICATES` (cyan): Retransmitted frames safely discarded by the sliding window.
3. **Rolling Event Feed (`RECENT TELEMETRY (LAST 5 EVENTS)`):**
   - Shows color-coded `[OK]`, `[DLQ]`, and `[DUP]` events in real time.
4. **Completion Banner:**
   - Transitions from `SYSTEM STATUS: LIVE` (cyan) to `MISSION COMPLETE` (green) at EOF.

---

## 4. Forensic Audit Log Inspection
After the replay finishes, open the generated mission log in `logs/` to show post-mortem auditability:

```bash
# List generated logs and view the latest one
ls -lt logs/
cat logs/mission-*.log
```

Point out:
- `MISSION ID` and `PROCESS ID` header.
- Timestamped `[OK]`, `[DLQ]`, and `[DUP]` entries flushed immediately during execution.
- Final `MISSION EXECUTION REPORT` summary matching the TUI counters.
