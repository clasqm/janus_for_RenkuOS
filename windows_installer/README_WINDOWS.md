# Janus C++ / Qt6 — Guida alla Compilazione per Windows (v0.5.0)

Questa cartella contiene gli script per **scaricare automaticamente le dipendenze Qt6/MinGW** e compilare l'eseguibile monolitico 1-file per Windows `Janus_v0.5.0_Standalone_Monolithic.exe`.

---

## 🚀 Metodo 1: Script Batch 1-Click (`build_windows_exe.bat`)

1. Fai doppio clic su **`build_windows_exe.bat`**.
2. Lo script:
   - Verificherà la presenza del compilatore `g++` e delle librerie `Qt6`.
   - Se non presenti, scaricherà ed installerà automaticamente **MSYS2 + MinGW-w64 + Qt6**.
   - Compilerà il codice fonte C++20 con ottimizzazioni `-O3`.
   - Genererà l'icona di risorsa ed effettuerà la pre-compilazione MOC di Qt.
   - Creerà l'eseguibile monolitico 1-file in **`dist\Janus_v0.5.0_Standalone_Monolithic.exe`**.

---

## ⚡ Novità di Janus v0.5.0
- **Supporto Multilingua & Rilevamento Lingua di Sistema**: Rilevamento automatico della lingua di sistema (`QLocale::system()`), supporto per Inglese, Italiano, Spagnolo, Francese e Tedesco con tooltip tradotti.
- **Menu Bar & Dialogo Impostazioni Lingua**: Menu `Impostazioni -> Lingua` con spunta `Lingua di Sistema` (che disabilita la selezione manuale quando attiva).
- **Menu Guida (`?`) -> Informazioni**: Finestra dialog About con versione v0.5.0, autore Leonardo Corato, data, licenza e repository.
- **Posizionamento Scheda Master**: Foto verde `MASTER` sempre in prima posizione a sinistra (`Position 0`).
