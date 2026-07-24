# Janus Duplicate Photo Finder C++ / Qt6 — Technical & Functional Requirements (v0.5.9)

This document defines the native desktop architecture for **Janus Duplicate Photo Finder** built with high-performance C++20 and Qt6.

---

## 1. Main Objectives
- **Interactive Similarity Tolerance Slider (dHash Bit Distance)**:
  - Responsive `QSlider` control allowing users to adjust perceptual matching sensitivity from `0` (Exact Bit Hash) to `15` (Loose / High Tolerance), with optimal default setting `4`.
  - State-aware enabling/disabling (active in Perceptual mode, greyed out in Exact mode) with live localized threshold descriptions across all 12 supported languages.
- **Native Multilingual Qt6 Desktop Interface (12 Languages with Embedded QIcon PNG Flags)**:
  - Automatic system language detection (`QLocale::system()`) with fallback to international English (🇬🇧 UK flag).
  - Native pixel PNG flag icons embedded into C++ byte arrays to guarantee HD color flag rendering on both Windows and Linux.
  - Special **50/50 diagonal split flag icon for Korean language**, combining South Korea (Taegeuk) and North Korea (Red Star) flag graphics.
  - Supported 12 languages: 🇬🇧 English, 🇮🇹 Italiano, 🇪🇸 Español, 🇫🇷 Français, 🇩🇪 Deutsch, 🇷🇺 Русский, 🇨🇳 中文, 🇯🇵 日本語, 🇰🇷 한국어, 🇸🇦 العربية, 🇷🇴 Română, 🇵🇹 Português.
  - Right-aligned top MenuBar elements (`Settings ⚙️` and `Help ?`) styled for full dark mode / light mode compatibility using Qt dynamic palettes.
  - Sober circular help button (`❓`) with subtle rounded borders.
  - Language settings dialog with `[x] Use System Language` checkbox (grays out manual dropdown when active).
  - About dialog showing Version `v0.5.9`, Author `Leonardo Corato (VDP Group)`, Date, MIT License, and repository URL.
  - Dynamic retranslation of all UI buttons, labels, progress bars, dialogs, and **tooltips**.
- **Extreme C++ Performance (Preventive Size Filtering & 8KB Header Sampling)**:
  - Groups files by exact file size (`std::unordered_map<uint64_t, vector<FileInfo>>`).
  - **Filters out >95% of unique files WITHOUT opening disk buffers or calculating heavy hashes**.
  - Fast 8KB header hash check before calculating full SHA-256 signatures only on surviving duplicate candidates.
  - **Lazy On-The-Fly Thumbnail Generation**: Image pixels are decoded from disk exclusively when rows enter the visible scroll viewport.
  - **Zero-Freeze UI**: Live 25ms element counter during Phase 1 directory indexing and explicit row progress streaming.
- **Cross-Platform**: Compiles natively on Linux, macOS, and Windows.

---

## 2. Architecture & Technologies
- **Core Language**: C++20 / C11
- **GUI Framework**: **Qt6 (Native C++)**
- **Build System**: `make` with `-O3 -march=native` and `pkg-config Qt6Widgets`.

---

## 3. 🚨 REGOLA TASSATIVA SUL VERSIONAMENTO (MANDATORY VERSIONING CHECKLIST)
- **Mandatory Version Increment**: Every functional update, bug fix, or optimization **MUST increment the project version** (e.g. `0.5.8` -> `0.5.9`).
- **CRITICAL: Coordinated Version Synchronization**: You MUST update the version string across ALL of the following target files simultaneously:
  1. `include/janus.h`: `#define JANUS_VERSION "0.5.9"`
  2. `CMakeLists.txt`: `project(Janus VERSION 0.5.9 LANGUAGES C CXX)`
  3. ⚠️ **`windows_installer/build_windows_exe.bat`**: **MUST UPDATE ALL OCCURRENCES OF VERSION STRING** (TITLE, `Janus_v0.5.9_Win64`, `Janus_v0.5.9_Standalone_Monolithic.exe`, debug launcher, C# launcher).
  4. `packaging/build_packages.py`: `VERSION = "0.5.9"`
  5. `packaging/build_appimage.py`: `VERSION = "0.5.9"`
  6. `packaging/deb/DEBIAN/control`: `Version: 0.5.9`
  7. `packaging/rpm/janus.spec`: `Version: 0.5.9`
  8. `scratch/remote_build_ts1.py` & `scratch/force_clean_ts1.py`: version string constants.
  9. `README.md` & `REQUIREMENTS.md`: header and pre-compiled package download links.

---

## 4. Version History
- **2026-07-24 (v0.5.1 C++ Qt6)**: 
  - Added 10 languages with country flags (🇬🇧 UK flag for English, 🇮🇹, 🇪🇸, 🇫🇷, 🇩🇪, 🇷🇺, 🇨🇳, 🇯🇵, 🇰🇷, 🇸🇦).
  - Right-aligned MenuBar controls (`Settings ⚙️` and `Help ❓`) using Qt `setCornerWidget`.
  - Converted all internal helper scripts from Italian to English.
- **2026-07-24 (v0.5.0 C++ Qt6)**: Initial multilingual system, MenuBar, Settings/About dialogs.
- **2026-07-24 (v0.4.1 C++ Qt6)**: Green Master photo card layout ordering fix.
