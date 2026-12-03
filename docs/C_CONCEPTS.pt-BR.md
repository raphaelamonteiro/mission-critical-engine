[🇺🇸 English](C_CONCEPTS.md) | 🇧🇷 Português

# Conceitos de C11 & Os 4 Pilares da Resiliência

Este guia conecta os recursos da linguagem C11 utilizados no **Mission Critical Engine** diretamente aos 4 pilares de sistemas resilientes apresentados na palestra **"Além do Try/Catch"**.

---

## 1. Contratos em Tempo de Compilação (`_Static_assert`, `offsetof`, Tipos de Largura Fixa)
- **Onde:** `include/telemetry.h`, `include/integrity.h`
- **Recursos:** `uint32_t`, `uint64_t`, `int32_t`, `_Static_assert`, `offsetof(TelemetryPacket, crc32)`
- **Conexão com a Resiliência (Pilar 2 — Integridade de Dados):**
  Em C para sistemas críticos, nunca assumimos que `int` tem 32 bits ou que uma struct não possui padding oculto do compilador. `_Static_assert` falha o build imediatamente se `TelemetryPacket` desviar de 24 bytes ou se `crc32` sair do offset 20. Erros barrados na compilação nunca derrubam uma espaçonave em órbita.

---

## 2. Aritmética Modular (`%`) & Arrays Estáticos
- **Onde:** `src/ring_buffer.c`, `src/idempotency.c`
- **Recursos:** `rb->head = (rb->head + 1) % RING_BUFFER_CAPACITY;`
- **Conexão com a Resiliência (Pilar 1 — Isolamento de Falhas & Zero Heap):**
  Em vez de `malloc`/`free` ou listas encadeadas, um array fixo combinado com `%` envolve os cursores circularmente em tempo $O(1)$. O consumo de memória é 100% conhecido na compilação — eliminando fragmentação de heap e falhas por esgotamento de memória (*OOM*).

---

## 3. Operadores Bitwise (`^`, `>>`, `&`, `~`)
- **Onde:** `src/integrity.c`, `src/fault_injector.c`
- **Recursos:** `pkt->value ^= 1;` (simulação de SEU) e `(crc >> 1) ^ 0xEDB88320;` (divisão polinomial CRC32)
- **Conexão com a Resiliência (Pilar 2 — Integridade de Dados):**
  Operações bit a bit validam cada byte matematicamente antes que qualquer regra de negócio confie no quadro. Um único bit invertido por um raio cósmico é detectado deterministicamente em vez de gerar corrupção silenciosa.

---

## 4. Ponteiros, `const`-Correctness & Retornos Explícitos
- **Onde:** `include/ring_buffer.h`, `src/ring_buffer.c`, `src/file_reader.c`
- **Recursos:** `bool rb_push(RingBuffer *rb, const TelemetryPacket *pkt);`
- **Conexão com a Resiliência (Pilar 1 & Pilar 4 — Degradação Graciosa):**
  Passar `const TelemetryPacket *` evita cópias desnecessárias de structs e garante que o pacote do produtor não seja mutado. Toda função pública valida ponteiros `NULL` e retorna um `bool` explícito em vez de lançar exceções ou desreferenciar memória inválida.

---

## 5. Relógios Monotônicos & Proteção contra Underflow
- **Onde:** `src/timeout.c`
- **Recursos:** `clock_gettime(CLOCK_MONOTONIC, &ts)` / `GetTickCount64()` e `if (current_time < start_time) return false;`
- **Conexão com a Resiliência (Pilar 4 — Degradação Graciosa):**
  Relógios de parede (*wall-clock*) podem andar para trás durante sincronizações NTP. Relógios monotônicos avançam apenas para frente, e a guarda explícita impede *wrap-around* de `uint64_t` ao comparar timestamps.
