[🇺🇸 English](DEMO.md) | 🇧🇷 Português

# Roteiro de Demonstração no Palco & Vídeo (`DEMO.pt-BR.md`)

## 1. Verificação Pré-Voo (Build Limpo)
Execute uma compilação limpa com todas as flags estritas de C11 antes de gravar ou subir ao palco:

```bash
make clean && make
```

Confirme zero avisos (*warnings*) e zero erros.

---

## 2. Iniciando o Replay Determinístico
Execute o motor em modo `REPLAY` utilizando o CSV de telemetria gravado:

```bash
./build/engine --replay data/telemetry_log.csv --delay 400
```

*(Para caos sintético ao vivo sem arquivo CSV, execute `./build/engine --delay 800`.)*

---

## 3. O que Destacar na TUI TrueColor
Enquanto o painel atualiza no próprio local (sem piscar o terminal), conduza a audiência por cada elemento visual:

1. **Cabeçalho (`MISSION CONTROL / DEEP SPACE NETWORK`):**
   - Exibe o modo ativo `SCENARIO: REPLAY (CSV)` (ou `DEMO (RANDOM)`) em lavanda.
2. **Contadores ao Vivo (`MISSION STATUS`):**
   - `RECEIVED` (branco): Total de quadros ingeridos do fluxo CSV.
   - `PROCESSED` (verde neon): Quadros aprovados em Timeout, CRC32 e Idempotência.
   - `CORRUPTED` (vermelho alerta): Quadros isolados na Dead-Letter Queue por divergência de CRC.
   - `TIMEOUTS` (amarelo): Quadros obsoletos isolados na DLQ após excederem `TIMEOUT_MS` (500 ms).
   - `DUPLICATES` (ciano): Quadros retransmitidos descartados com segurança pela janela deslizante.
3. **Feed de Eventos Recentes (`RECENT TELEMETRY (LAST 5 EVENTS)`):**
   - Exibe eventos `[OK]`, `[DLQ]` e `[DUP]` coloridos em tempo real.
4. **Banner de Conclusão:**
   - Transiciona de `SYSTEM STATUS: LIVE` (ciano) para `MISSION COMPLETE` (verde) ao atingir o EOF, imprimindo também o total de pacotes rejeitados por Backpressure (`[TOTAL] Packets rejected by Backpressure`).

---

## 4. Inspeção do Log Forense de Auditoria
Após o término do replay, abra o log de missão gerado em `logs/` para demonstrar auditabilidade pós-morte:

```bash
# Listar os logs gerados e visualizar o mais recente
ls -lt logs/
cat logs/mission-*.log
```

Destaque:
- Cabeçalho com `MISSION ID` e `PROCESS ID`.
- Entradas `[OK]`, `[DLQ]` e `[DUP]` com timestamp gravadas imediatamente durante a execução.
- Resumo final `MISSION EXECUTION REPORT` batendo exatamente com os contadores da TUI.
