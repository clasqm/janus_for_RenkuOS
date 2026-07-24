# Janus Duplicate Photo Finder C++ / Qt6 — Requisiti Tecnico-Funzionali (v0.4.0)

Questo documento definisce l'architettura desktop nativa a **prestazioni estreme in C++ / Qt6** per **Janus Duplicate Photo Finder**.

---

## 1. Obiettivi Principali
- **Interfaccia Grafica Desktop Nativa Qt6 (Stesso Design Ricco della Versione Python)**:
  - Stile visivo curato con schede master in verde (`#22c55e`), schede duplicato in rosso (`#ef4444`), schede selezionate in blu (`#3b82f6`).
  - Badge intelligenti **`🔗 LINK (4 attivi, 1 nel Cestino)`** con conteggio in tempo reale delle copie presenti nel Cestino.
- **Prestazioni Estreme C++ (Filtro Preventivo sulle Dimensioni & Campionamento 8KB)**:
  - Raggruppamento preventivo per dimensione file (`std::unordered_map<uint64_t, vector<FileInfo>>`).
  - **Scarto immediato del 95%+ dei file con dimensione unica SENZA mai aprire il disco o calcolare hash**.
  - Campionamento veloce primi 8KB prima del calcolo SHA-256 finale.
  - **Generazione Anteprime On-The-Fly (Lazy Loading)**: Le immagini vengono decodificate da disco esclusivamente per le righe visibili nel viewport di scorrimento, azzerando il consumo di RAM.
  - **Flusso GUI Zero-Freeze**: Ticker dinamico per la Fase 1 a 20 FPS e avanzamento esplicito righe `Sto generando riga N di Totale (X%)`.
- **Multipiattaforma Nativa**: Compilabile su Linux, macOS e Windows.

---

## 2. Architettura & Tecnologie
- **Linguaggio Core**: C++20 / C11
- **GUI Framework**: **Qt6 (C++ Native)**
- **Compilazione**: `make` con `-O3 -march=native` e `pkg-config Qt6Widgets`.

---

## 3. 🚨 REGOLA TASSATIVA SUL VERSIONAMENTO (MANDATORY VERSIONING RULE)
- **Incremento Obbligatorio ad ogni Rilascio**: Ogni volta che vengono apportate modifiche funzionali, ottimizzazioni di performance o fix significativi, la versione del progetto **DEVE essere incrementata** (es. `0.3.0` -> `0.4.0`).
- **Sincronizzazione Obbligatoria su Tutti i File**: La versione deve essere aggiornata in modo coordinato su:
  1. `include/janus.h`: `#define JANUS_VERSION "0.4.0"`
  2. `CMakeLists.txt`: `project(JanusC VERSION 0.4.0 LANGUAGES CXX)`
  3. `windows_installer/build_windows_exe.bat`: cartella `Janus_v0.4.0_Win64`, file `Janus_v0.4.0_Standalone_Monolithic.exe`, `%TEMP%\JanusPhotoFinder_v040`.
  4. `windows_installer/README_WINDOWS.md`: intestazione e changelog.
  5. `REQUIREMENTS.md`: intestazione e registro cronologico.

---

## 4. Cronologia delle Versioni
- **2026-07-24 (v0.4.0 C++ Qt6)**: 
  - Generazione anteprime On-The-Fly (Lazy Loading) al passaggio dello scroll.
  - Ticker dinamico a 25ms per la Fase 1 (Conteggio elementi in tempo reale).
  - Tracciamento avanzamento righe griglia (`Sto generando riga N di Totale`).
  - Deploy automatico e pulizia ricorsiva profonda del server remoto SMB.
- **2026-07-23 (v0.3.0 C++ Qt6)**: Rilevamento Hard Link NTFS via Win32 API (`GetFileInformationByHandle`), percorsi di rete Windows `P:\...`, launcher C# 1-file ad avvio istantaneo e sistema di log `janus_debug.log`.
- **2026-07-23 (v0.2.0 C++ Qt6)**: Riscritura completa del motore in C++ con Qt6 GUI nativa, filtro preventivo per dimensione e badge Cestino.
