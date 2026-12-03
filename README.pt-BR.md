# 🛰️ Mission Critical Engine

<div align="center">

![Standard: C11](https://img.shields.io/badge/C11-ISO%2FIEC%209899%3A2011-8B5CF6.svg?style=flat-square&logo=c&logoColor=white)
![Allocation: Zero Dynamic Heap](<https://img.shields.io/badge/Memory-Zero%20Heap%20(No%20malloc)-6366F1.svg?style=flat-square>)
![Quality: Strict Compiler](https://img.shields.io/badge/Compiler--Wall%20-Wextra%20-Wpedantic%20-Wshadow%20-Wconversion-3B82F6.svg?style=flat-square)
![Platform: Cross-Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows%20%7C%20macOS-60A5FA.svg?style=flat-square)
![License: MIT](https://img.shields.io/badge/License-MIT-A78BFA.svg?style=flat-square)

![Talk: Além do Try/Catch](https://img.shields.io/badge/Talk-Al%C3%A9m%20do%20Try%2FCatch-8B5CF6.svg?style=flat-square)
![DevFest 2026](https://img.shields.io/badge/DevFest-2026-6366F1.svg?style=flat-square)

**Motor de telemetria espacial de alta resiliência em C11 puro demonstrando FDIR (Detecção, Isolamento e Recuperação de Falhas) sem alocação dinâmica em heap ou blocos `try/catch`.**

</div>

---

<p align="center">
  <a href="./README.md">🇺🇸 English</a> | 🇧🇷 Português
</p>

---

## 🌌 O Problema do Mundo Real: Falácias de Deutsch & Telemetria Espacial

Em 1994, **Peter Deutsch** formulou as *Falácias da Computação Distribuída* — suposições que engenheiros de software costumam fazer por sua conta e risco:

1. **A rede é confiável** — Raios cósmicos causam *Single-Event Upsets* (SEU) que invertem bits em trânsito.
2. **A latência é zero** — Atrasos de propagação eletromagnética tornam quadros de telemetria obsoletos antes mesmo de chegarem.
3. **A largura de banda é infinita** — Enlaces não confiáveis disparam retransmissões e pacotes duplicados.
4. **A topologia não muda** — Estações terrestres precisam degradar graciosamente quando enlaces caem ou degradam.

Em runtimes de alto nível, desenvolvedores frequentemente envolvem código frágil em blocos `try/catch` e alocam objetos livremente no *Heap*. Em sistemas aeroespaciais críticos (regidos por **MISRA-C**, **DO-178C** e **NASA JPL Power of 10**), uma exceção não capturada, o custo de *stack unwinding* ou fragmentação de *heap* por `malloc` pode causar a perda irreversível de uma missão.

O **Mission Critical Engine** resolve esses desafios na raiz em **C11 puro**:
- **Zero Alocação Dinâmica em Heap:** Todos os buffers e janelas são dimensionados estaticamente em tempo de compilação.
- **Verificação Matemática:** Cada quadro é validado com IEEE 802.3 CRC32 antes que seu payload seja confiado.
- **Limites Determinísticos:** Enfileiramento circular $O(1)$ estrito e deduplicação limitada por janela deslizante.
- **Auditabilidade Forense:** Cada execução gera um log imutável com timestamp (`logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`) junto a uma TUI ANSI TrueColor em tempo real.

---

## 🏛️ Arquitetura do Sistema

```text
   [ ENLACE SATÉLITE (DEMO) ]         [ LOG GRAVADO (REPLAY) ]
   (Sintético + Bit-Flip XOR)         (data/telemetry_log.csv)
               │                                  │
               └────────────────┬─────────────────┘
                                ▼
             ┌──────────────────────────────────────┐
             │  1. Deadline / Timeout Monotônico    │
             │     (CLOCK_MONOTONIC / GetTickCount) │
             └──────────────────┬───────────────────┘
                                │
                 ├──( Expirado > 500 ms )─► [ Dead-Letter Queue (DLQ) ]
                 │                                       ▲
             ┌───▼──────────────────────────────────┐    │
             │  2. Verificação de Integridade CRC32 │    │
             │     Polinômio 0xEDB88320             │    │
             └───┬──────────────────────────────────┘    │
                 │                                       │
                 ├──( Checksum Divergente )──────────────┘
                 │
             ┌───▼──────────────────────────────────┐
             │  3. Janela Deslizante de Idempotência│
             │     Histórico Circular (64 seq_ids)  │
             └───┬──────────────────────────────────┘
                 │
                 ├──( seq_id Duplicado )──► [ Descarte Seguro ]
                 │
             ┌───▼──────────────────────────────────┐
             │  4. Ring Buffer Circular (Zero Heap) │
             │     FIFO Estático O(1) (64 slots)    │
             └───┬──────────────────────────────────┘
                 │
                 ├──► [ Consumidor da Missão ]
                 └──► [ TUI ANSI TrueColor + logs/mission-<PID>-<TIMESTAMP>.log ]
```

---

## 🛡️ Os 4 Pilares da Resiliência

| Pilar | Mecanismo | Garantia Crítica |
| :--- | :--- | :--- |
| **1. Isolamento de Falhas** | `RingBuffer` estático + `Dead-Letter Queue` | Zero `malloc`/`free`, latência limitada $O(1)$, quadros inválidos nunca alcançam o consumidor. |
| **2. Integridade de Dados** | IEEE 802.3 `CRC32` (`0xEDB88320`) + `_Static_assert` | Detecta bit-flips por raios cósmicos antes da leitura do payload; layout ABI verificado na compilação. |
| **3. Idempotência** | `IdempotencyWindow` circular (64 slots) | Neutraliza retransmissões de rádio; garante transições de estado no máximo uma vez (*at-most-once*). |
| **4. Degradação Graciosa** | `timeout_is_expired()` monotônico | Imune a saltos de NTP/relógio do SO; quadros obsoletos vão para a DLQ sem interromper a execução. |

---

## 🚀 Compilação

Construído com **ISO C11** e avisos estritos habilitados (`-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion`).

### Pré-requisitos
- `gcc` (compatível com C11: GCC no Linux/macOS ou MinGW-w64 no Windows)
- `make` (GNU Make)

```bash
# Limpar artefatos anteriores e compilar com flags estritas
make clean && make
```

---

## 🎮 Executando o Motor

O binário suporta dois modos principais via linha de comando:

### 1. Caos Sintético ao Vivo (modo `DEMO`)
Gera quadros contínuos com injeção determinística de falhas (`RANDOM_SEED = 0xC0FFEE`, `FAULT_INJECTION_RATE = 20%`):
```bash
# Execução padrão (800ms de atraso entre quadros)
./build/engine

# Ritmo mais rápido para demonstração ao vivo
./build/engine --delay 300
```

### 2. Replay Determinístico de CSV (modo `REPLAY`)
Reproduz quadros pré-gravados do disco (preservando timestamps originais e aplicando detecção de timeout, backpressure, CRC32 e idempotência):
```bash
# Replay padrão de telemetria
./build/engine --replay data/telemetry_log.csv --delay 400

# Replay de casos extremos
./build/engine --replay data/telemetry_log_edge.csv --delay 400
```

### 3. Usando alvos do `Makefile`
```bash
make run
make run ARGS="--replay data/telemetry_log.csv --delay 400"
```

---

## 📋 Log de Auditoria Forense (`logs/mission-<PID>-<TIMESTAMP>.log`)

Cada execução cria automaticamente um log imutável com descarga imediata (`fflush`) dentro de `logs/` no formato `logs/mission-<PID>-<YYYYMMDD>-<HHMMSS>.log`:

- Registra `MISSION ID`, `PROCESS ID` e `EXECUTION MODE`.
- Grava eventos `[OK]`, `[DLQ]` e `[DUP]` com timestamp em tempo real.
- Escreve o relatório final `MISSION EXECUTION REPORT` (`Received`, `Processed`, `Corrupted`, `Timeouts`, `Duplicates`) no encerramento.

---

## 📂 Estrutura do Projeto

```text
mission-critical-engine/
├── data/                   # Logs CSV pré-gravados para replay determinístico
├── docs/                   # Arquitetura, conceitos C11 e roteiro de palco (EN / PT-BR)
├── include/                # Headers dos módulos com contratos padrão MISRA/NASA
├── logs/                   # Logs forenses gerados (mission-<PID>-<TS>.log)
├── src/                    # Implementação em C11 (zero alocação em heap)
├── CHANGELOG.md            # Histórico de versões
├── LICENSE                 # Licença MIT
└── Makefile                # Build incremental com dependências automáticas .d
```

---

## 📄 Licença

Distribuído sob a **Licença MIT**. Consulte [LICENSE](LICENSE) para mais detalhes.
