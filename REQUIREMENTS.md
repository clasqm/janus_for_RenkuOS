# Janus Duplicate Photo Finder C++ / Qt6 — Requisiti Tecnico-Funzionali (v0.5.0)

Questo documento definisce l'architettura desktop nativa a **prestazioni estreme in C++ / Qt6** per **Janus Duplicate Photo Finder**.

---

## 1. Obiettivi Principali
- **Interfaccia Grafica Desktop Nativa Qt6 Multilingua**:
  - Rilevamento automatico della lingua di sistema (`QLocale::system()`) con fallback a Inglese internazionale.
  - Traduzione dinamica di tutti i pulsanti, etichette, progress bar, dialoghi e **tooltip**.
  - Menu Bar con menu **`Impostazioni -> Lingua...`** (con spunta `Lingua di sistema` che disabilita la scelta manuale).
  - Menu **`? -> Informazioni su Janus`** (About dialog con Versione v0.5.0, Autore Leonardo Corato, Data, Licenza MIT e Link Repository).
  - Stile visivo curato con schede master in verde (`#22c55e`), schede duplicato in rosso (`#ef4444`), schede selezionate in blu (`#3b82f6`).
  - Scheda Master verde **sempre in prima posizione a sinistra (`Position 0`)**.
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
- **Incremento Obbligatorio ad ogni Rilascio**: Ogni volta che vengono apportate modifiche funzionali, ottimizzazioni di performance o fix significativi, la versione del progetto **DEVE essere incrementata** (es. `0.4.1` -> `0.5.0`).
- **Sincronizzazione Obbligatoria su Tutti i File**: La versione deve essere aggiornata in modo coordinato su:
  1. `include/janus.h`: `#define JANUS_VERSION "0.5.0"`
  2. `CMakeLists.txt`: `project(JanusC VERSION 0.5.0 LANGUAGES CXX)`
  3. `windows_installer/build_windows_exe.bat`: cartella `Janus_v0.5.0_Win64`, file `Janus_v0.5.0_Standalone_Monolithic.exe`, `%TEMP%\JanusPhotoFinder_v050`.
  4. `windows_installer/README_WINDOWS.md`: intestazione e changelog.
  5. `REQUIREMENTS.md`: intestazione e registro cronologico.

---

## 4. Cronologia delle Versioni
- **2026-07-24 (v0.5.0 C++ Qt6)**: 
  - Supporto Multilingua automatico (System Language detection: EN, IT, ES, FR, DE) con traduzione completa dei tooltip.
  - Menu Bar con `Impostazioni -> Lingua...` (spunta `Lingua di Sistema`) e menu `? -> Informazioni su Janus` (About dialog).
  - Persistenza della lingua scelta tramite `QSettings`.
- **2026-07-24 (v0.4.1 C++ Qt6)**: Fix posizionamento scheda Master verde (garantita al primo posto a sinistra), ripristino percorsi file e bottoni per scheda.
- **2026-07-24 (v0.4.0 C++ Qt6)**: Generazione anteprime On-The-Fly (Lazy Loading) al passaggio dello scroll.
