<div align="center">

# 🛰️ Mission Critical Engine

![Standard: C11](https://img.shields.io/badge/C11-ISO%2FIEC%209899%3A2011-8B5CF6.svg?style=flat-square&logo=c&logoColor=white)
![Allocation: Zero Dynamic Heap](<https://img.shields.io/badge/Memory-Zero%20Heap%20Pipeline%20(No%20malloc)-6366F1.svg?style=flat-square>)
![Platform: Cross-Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows%20%7C%20macOS-60A5FA.svg?style=flat-square)
![License: MIT](https://img.shields.io/badge/License-MIT-A78BFA.svg?style=flat-square)
![DevFest 2026](https://img.shields.io/badge/DevFest-2026-6366F1.svg?style=flat-square)

**Simulador de processamento de telemetria espacial em C11 puro demonstrando conceitos de FDIR (Detecção, Isolamento e Recuperação de Falhas), limites estáticos de memória e tratamento determinístico de erros sem blocos `try/catch`.**

*Demonstração prática da palestra:*<br>
**🎤 "Além do Try/Catch: Como projetar software resiliente para o mundo real?"**<br>
*(Inglês: "Beyond Try/Catch: Designing Resilient Software for the Real World")*<br>
DevFest 2026 · São José dos Campos · Trilha Community

<p>
  <a href="./README.md">🇺🇸 English</a> | <a href="./README.pt-BR.md">🇧🇷 Português</a>
</p>

</div>

---

## 📑 Índice

- [O Problema do Mundo Real: Falácias de Deutsch & Telemetria Espacial](#-o-problema-do-mundo-real-falácias-de-deutsch--telemetria-espacial)
- [Arquitetura do Sistema](#-arquitetura-do-sistema)
- [Os 4 Pilares da Resiliência](#-os-4-pilares-da-resiliência)
- [Compilação e Execução](#-compilação-e-execução)
- [Logs de Auditoria Forense](#-logs-de-auditoria-forense)
- [Demonstração da Missão](#-demonstração-da-missão)
- [Estrutura do Projeto](#-estrutura-do-projeto)
- [Limitações Conhecidas e Escopo](#-limitações-conhecidas-e-escopo)
- [Índice da Documentação](#-índice-da-documentação)
- [Licença](#-licença)

---

## 🌌 O Problema do Mundo Real: Falácias de Deutsch & Telemetria Espacial

Em 1994, **Peter Deutsch** formulou as *Falácias da Computação Distribuída* — premissas que sistemas de software frequentemente violam em condições reais de operação:

1. **A rede é confiável** — Raios cósmicos causam *Single-Event Upsets* (SEUs) que invertem bits em trânsito.
2. **A latência é zero** — Atrasos de propagação e enfileiramento tornam quadros de telemetria obsoletos antes do processamento.
3. **A largura de banda é infinita** — Enlaces instáveis disparam retransmissões, pacotes duplicados e saturação do consumidor.
4. **A topologia não muda** — Estações terrestres precisam degradar graciosamente quando enlaces falham ou degradam.

Em runtimes de alto nível, desenvolvedores frequentemente envolvem operações de E/S em blocos `try/catch` e alocam objetos livremente no *heap*. Em software aeroespacial crítico (inspirado em **MISRA-C**, **DO-178C** e **NASA JPL Power of 10**), exceções não tratadas, custo de *stack unwinding* ou fragmentação de *heap* por `malloc` podem comprometer o determinismo do sistema.

O **Mission Critical Engine** explora esses desafios em **ISO C11**:

- **Zero Alocação em Heap no Pipeline de Telemetria:** As estruturas centrais (`RingBuffer`, `IdempotencyWindow`, `TelemetryPacket` e histórico de eventos da TUI) são dimensionadas estaticamente em tempo de compilação.
- **Integridade de Dados com CRC32:** Cada quadro é validado com IEEE 802.3 CRC32 (`0xEDB88320`) antes de seu payload ser aceito.
- **Enfileiramento Limitado e Backpressure:** Buffers circulares $O(1)$ de capacidade fixa e deduplicador por janela deslizante limitada de 64 posições.
- **Auditabilidade Forense:** Cada execução grava um log com timestamp e descarga imediata (`logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`) junto a uma interface de terminal (TUI) ANSI TrueColor em tempo real.

---

## 🏛️ Arquitetura do Sistema

O laço de ingestão em `src/main.c` roteia cada `TelemetryPacket` recebido (24 bytes, verificados em tempo de compilação com `_Static_assert`) por um pipeline FDIR ordenado:

```text
   [ ENLACE SATÉLITE (DEMO) ]         [ CSV GRAVADO (REPLAY) ]
   (Pacotes Sintéticos)               (data/telemetry_log.csv)
               │                                  │
               └────────────────┬─────────────────┘
                                ▼
              ┌───────────────────────────────────┐
              │  Cálculo CRC32 + Injeção de Falha │
              │  SEU (taxa de 20% de bit-flip)    │
              └─────────────────┬─────────────────┘
                                ▼
              ┌───────────────────────────────────┐
              │  1. Verificação de Backpressure   │
              │     rb_is_full(&main_buffer)      │
              └─────────────────┬─────────────────┘
                                ├──( Cheio: 64 slots )──► [ Log: REJECTED_FULL ]
                                ▼
              ┌───────────────────────────────────┐
              │  2. Timeout / Deadline Monotônico │
              │     (limite > 500 ms)             │
              └─────────────────┬─────────────────┘
                                ├──( Expirado )─────────► [ Dead-Letter Queue (dlq) ]
                                ▼
              ┌───────────────────────────────────┐
              │  3. Verificação CRC32             │
              │     Polinômio 0xEDB88320          │
              └─────────────────┬─────────────────┘
                                ├──( Divergente )───────► [ Dead-Letter Queue (dlq) ]
                                ▼
              ┌───────────────────────────────────┐
              │  4. Janela de Idempotência        │
              │     Histórico Circular (64 slots) │
              └─────────────────┬─────────────────┘
                                ├──( seq_id Duplicado )─► [ Descarte Seguro + Log ]
                                ▼
              ┌───────────────────────────────────┐
              │  5. Ring Buffer Principal (FIFO)  │
              │     Array Estático O(1) (64 slots)│
              └─────────────────┬─────────────────┘
                                │
                                ├──► [ Consumidor Lento (rb_pop a cada 20 pacotes) ]
                                └──► [ TUI ANSI TrueColor + Log Forense ]
```

---

## 🛡️ Os 4 Pilares da Resiliência

| Pilar | Implementação | Comportamento e Garantia |
| :--- | :--- | :--- |
| **1. Integridade** | `CRC32` IEEE 802.3 (`0xEDB88320`) em `integrity.c` + `_Static_assert` em `telemetry.h` | Calcula CRC32 bit a bit sobre os primeiros 20 bytes (`offsetof(TelemetryPacket, crc32)`). Detecta bit-flips no payload antes do processamento; tamanho do pacote (24 bytes) e layout de campos são validados na compilação. |
| **2. Controle de Fluxo** | `RingBuffer` estático (`RING_BUFFER_CAPACITY = 64`) + checagem de backpressure `rb_is_full()` | Oferece enfileiramento/desenfileiramento FIFO circular em $O(1)$ sem alocação dinâmica. Um consumidor lento simulado consome 1 quadro a cada 20 pacotes recebidos (`received % 20 == 0`); quando cheio, novos quadros são rejeitados com `REJECTED_FULL`. |
| **3. Contenção** | `RingBuffer` `dlq` separado + `IdempotencyWindow` (`IDEMPOTENCY_WINDOW = 64`) | Quadros corrompidos e expirados são isolados em `dlq` para que payloads inválidos nunca entrem em `main_buffer`. Valores de `seq_id` duplicados dentro da janela de 64 posições são descartados, oferecendo aceitação limitada *at-most-once*. |
| **4. Continuidade Operacional** | Relógios monotônicos (`timeout.c`) + TUI ANSI TrueColor e logger forense (`tui.c`) | Usa `CLOCK_MONOTONIC` (POSIX/MinGW) ou `GetTickCount64()` (MSVC Windows) para evitar saltos de relógio/NTP. Quadros obsoletos, corrompidos ou duplicados são contidos sem travar ou interromper o laço. |

---

## 🚀 Compilação e Execução

Compilado com **ISO C11** e avisos estritos do compilador (`-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g -O2`).

### Pré-requisitos

- `gcc` (compatível com C11: GCC no Linux/macOS ou MinGW-w64 no Windows)
- `make` (GNU Make)

### Compilação

```bash
# Limpar artefatos anteriores e compilar
make clean && make
```

O executável compilado é gerado em `build/engine` (ou `build/engine.exe` no Windows).

### Modos de Execução

O binário suporta dois modos via argumentos de linha de comando (`--replay <csv_file>` e `--delay <ms>`, sendo `800` ms o padrão de `--delay`):

#### 1. Simulação Sintética ao Vivo (modo `DEMO (RANDOM)`)

Gera quadros sintéticos de telemetria (`seq_id` incrementando a partir de `0`, `sensor_id = 42`) com injeção determinística de falhas via PRNG (`RANDOM_SEED = 0xC0FFEE`, `FAULT_INJECTION_RATE = 20%`):

```bash
# Execução padrão (800 ms de atraso entre quadros)
./build/engine

# Ritmo mais rápido para demonstrações ao vivo
./build/engine --delay 300
```

#### 2. Replay Determinístico de CSV (modo `REPLAY (CSV)`)

Lê quadros pré-gravados (`seq_id,sensor_id,timestamp_ms,value,status`) do disco. Na implementação atual, `fault_injector_corrupt()` (taxa de 20% de bit-flip SEU) também atua durante o replay, e timeouts são detectados quando `max_timestamp_seen - pkt.timestamp_ms > 500` ms:

```bash
# Replay padrão de telemetria (105 quadros)
./build/engine --replay data/telemetry_log.csv --delay 400

# Replay de casos extremos (timestamps fora de ordem, duplicatas, backpressure)
./build/engine --replay data/telemetry_log_edge.csv --delay 400
```

Datasets disponíveis em `data/`: `telemetry_log.csv`, `telemetry_log_edge.csv`, `telemetry_log_v1.csv` e `telemetry_log_v2.csv`.

#### 3. Usando alvos do `Makefile`

```bash
make run
make run ARGS="--replay data/telemetry_log.csv --delay 400"
make help
```

---

## 📋 Logs de Auditoria Forense

Cada execução cria um arquivo de log com descarga imediata (`fflush`) em `logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`:

- **Cabeçalho da Sessão:** Registra `MISSION ID` (`MCE-<PID>`), `PROCESS ID` e `EXECUTION MODE` (`DEMO (RANDOM)` ou `REPLAY (CSV)`).
- **Eventos em Tempo Real:** Grava eventos com timestamp `[OK]`, `[DLQ]` (`REJECTED_FULL`, `TIMEOUT`, `CRC (COSMIC RAY)`, `CRC INVALID`) e `[DUP]`.
- **Relatório Final:** Escreve `MISSION EXECUTION REPORT` com os contadores `Received`, `Processed`, `Corrupted`, `Timeouts` e `Duplicates` no encerramento.

Exemplo extraído de `logs/mission-05744-20261204-234607.log`:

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

## 🎬 Demonstração da Missão

Veja o Mission Critical Engine em ação simulando uma estação terrestre recebendo telemetria sob condições de enlace não confiável:

- Ingestão e processamento normal de telemetria (`[OK]`)
- Retransmissões e detecção de duplicatas (`[DUP]`)
- Isolamento de corrupção por raios cósmicos via CRC32 (`[DLQ]`)
- Saturação do ring buffer e backpressure (`REJECTED_FULL`)
- TUI ANSI TrueColor em tempo real e relatório forense de execução

<p align="center">
  <a href="docs/mission-demo.mp4">
    <img src="https://github.com/user-attachments/assets/b1159394-0c8a-4c74-8794-03e9eb39baf2" alt="Demonstração do Mission Critical Engine" width="85%">
  </a>
</p>

<p align="center">
  <a href="docs/mission-demo.mp4">▶ Assistir Demonstração Completa (MP4)</a>
</p>

---

## 📂 Estrutura do Projeto

```text
mission-critical-engine/
├── data/                   # Datasets CSV pré-gravados para replay determinístico
├── docs/                   # Guias de arquitetura, conceitos C11 e roteiro de palco
├── include/                # Headers dos módulos e contratos em compilação
├── logs/                   # Logs forenses gerados (mission-<PID>-<TS>.log)
├── src/                    # Implementação em C11 puro
├── CHANGELOG.md            # Histórico de versões
├── LICENSE                 # Licença MIT
└── Makefile                # Build incremental com dependências automáticas .d
```

---

## ⚠️ Limitações Conhecidas e Escopo

Este projeto é uma **demonstração educacional e de palestra** sobre padrões de resiliência — não se trata de um sistema FDIR de produção nem de software de voo certificado pela NASA/JPL:

- **Escopo de Zero Alocação em Heap:** O pipeline de telemetria (`RingBuffer`, `IdempotencyWindow`, `TelemetryPacket` e histórico de eventos da TUI) possui zero alocação dinâmica em heap (`malloc`/`free`). Contudo, fluxos padrão `FILE*` (`fopen`) são usados na fronteira da aplicação para leitura de CSVs e escrita dos logs forenses.
- **Semântica Limitada At-Most-Once:** `IdempotencyWindow` rastreia os últimos 64 valores `seq_id` aceitos (`IDEMPOTENCY_WINDOW = 64`), portanto não oferece garantia global de entrega *exactly-once*.
- **Comportamento de Timeout por Modo:** No modo `REPLAY`, o timeout compara o `timestamp_ms` de cada quadro com `max_timestamp_seen` (`> 500` ms). No modo `DEMO`, `pkt.timestamp_ms` é amostrado imediatamente antes de `timeout_is_expired()`, de modo que timeouts só ocorrem em `DEMO` se a execução travar por mais de 500 ms.
- **Injeção de Falhas no Replay:** `fault_injector_corrupt()` é executado tanto no modo `DEMO` quanto no modo `REPLAY` na taxa configurada de 20%.
- **Capacidade da DLQ e Backpressure:** `config.h` define `DLQ_CAPACITY` como `16`, enquanto `dlq` em `main.c` é instanciado como `RingBuffer` (`64` posições). Quadros rejeitados por backpressure (`REJECTED_FULL`) são registrados no log e contabilizados em `rejected_full`, em vez de serem inseridos em `dlq`.

---

## 📚 Índice da Documentação

- [Arquitetura & Pipeline FDIR](docs/ARCHITECTURE.pt-BR.md) ([EN](docs/ARCHITECTURE.md))
- [Conceitos de C11 & Sistemas Críticos](docs/C_CONCEPTS.pt-BR.md) ([EN](docs/C_CONCEPTS.md))
- [Roteiro de Demonstração em Palco](docs/DEMO.pt-BR.md) ([EN](docs/DEMO.md))
- [Referência de Logs de Telemetria](docs/TELEMETRY_LOG.md)
- [Changelog](CHANGELOG.md)

---

## 📄 Licença

Distribuído sob a **Licença MIT**. Consulte [LICENSE](LICENSE) para mais detalhes.
