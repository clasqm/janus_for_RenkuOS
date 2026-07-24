# Janus C++ / Qt6 — Guida alla Compilazione per Windows (v0.4.1)

Questa cartella contiene gli script per **scaricare automaticamente le dipendenze Qt6/MinGW** e compilare l'eseguibile monolitico 1-file per Windows `Janus_v0.4.1_Standalone_Monolithic.exe`.

---

## 🚀 Metodo 1: Script Batch 1-Click (`build_windows_exe.bat`)

1. Fai doppio clic su **`build_windows_exe.bat`**.
2. Lo script:
   - Verificherà la presenza del compilatore `g++` e delle librerie `Qt6`.
   - Se non presenti, scaricherà ed installerà automaticamente **MSYS2 + MinGW-w64 + Qt6**.
   - Compilerà il codice fonte C++20 con ottimizzazioni `-O3`.
   - Genererà l'icona di risorsa ed effettuerà la pre-compilazione MOC di Qt.
   - Creerà l'eseguibile monolitico 1-file in **`dist\Janus_v0.4.1_Standalone_Monolithic.exe`**.

---

## ⚡ Novità di Janus v0.4.1
- **Posizionamento Scheda Master**: Garanzia matematica che la foto verde `MASTER` sia sempre la prima a sinistra (`Position 0`).
- **Ripristino Completo UI**: Visualizzazione percorso completo file sotto ogni scheda, bottoni individuali `Link`, `Elimina`, `Imposta Master` e bottoni d'azione di gruppo.
- **Generazione Anteprime On-The-Fly (Lazy Loading)** al passaggio dello scroll.
- **Ticker Dinamico a 25ms in Fase 1** (Conteggio elementi in tempo reale).
- **Eseguibile Monolitico Singolo v0.4.1 (.exe)**.
