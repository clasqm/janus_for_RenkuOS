# Janus — High-Performance Native C++20 / Qt6 Duplicate Photo Finder ⚡ (v0.5.9)

forked from https://codeberg.org/leocorx/janus  

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![Qt6](https://img.shields.io/badge/Qt-6.x-green.svg)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey.svg)](#-pre-compiled-binaries-ready-to-use)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Janus** is an ultra-fast, lightweight native C++20 / Qt6 desktop application designed for scanning, visually comparing, deduplicating, and hard-linking duplicate photos across Linux and Windows systems with minimal memory usage and zero user interface lag.

![Janus GUI Interface](screenshot/example.png)

---

## 📦 Pre-compiled Binaries & Installers (Ready-to-Use)

Pre-compiled standalone executables and native distribution packages are provided directly inside the [`build/`](build/) directory:

- 🚀 **Linux Standalone AppImage (`.AppImage`)** *(Universal for ALL Linux Distros - No Installation Required)*:  
  [`build/Janus-0.5.9-x86_64.AppImage`](build/Janus-0.5.9-x86_64.AppImage)  
  *(Single 1-file executable. Run on Ubuntu, Debian, RedHat, Fedora, Arch, Mint, SUSE without root rights via `chmod +x Janus-0.5.9-x86_64.AppImage && ./Janus-0.5.9-x86_64.AppImage`).*

- 📦 **Debian / Ubuntu Package (`.deb`)** *(Debian/Ubuntu Package Manager Installer)*:  
  [`build/janus_0.5.9_amd64.deb`](build/janus_0.5.9_amd64.deb)  
  *(Native Debian/Ubuntu system package. Installs binary to `/usr/bin/janus` and desktop launcher to system menu via `sudo apt install ./janus_0.5.9_amd64.deb`).*

- 📦 **RedHat / Fedora / RHEL Package (`.rpm`)** *(RedHat/Fedora/RHEL Package Manager Installer)*:  
  [`build/janus-0.5.9-1.x86_64.rpm`](build/janus-0.5.9-1.x86_64.rpm)  
  *(Native RHEL/Fedora system package. Installs binary to `/usr/bin/janus` and desktop launcher to system menu via `sudo dnf install ./janus-0.5.9-1.x86_64.rpm`).*

- 🪟 **Windows 64-bit Monolithic Standalone Executable (`.exe`)**:  
  [`build/Janus_v0.5.9_Standalone_Monolithic.exe`](build/Janus_v0.5.9_Standalone_Monolithic.exe)  
  *(Single 1-file Windows executable bundled with Qt6 runtime. Instant startup <50ms without installation).*

- 🐧 **Linux Compiled Binary (CachyOS x86_64 / Arch)**:  
  [`build/janus_cachyos_x86_64`](build/janus_cachyos_x86_64)  
  *(Native x86_64 binary compiled with GCC -O3 -march=native on CachyOS).*

- 🍏 **macOS Support**:  
  *macOS testing is currently underway and native Apple Silicon / Intel builds will be published soon!*

---

## 🔍 Why Janus? (Comparison with Existing Tools)

There are outstanding duplicate finders available today, but **Janus** was built to solve specific usability, visual comparison, and RAM bottlenecks:

### 🔹 Compared to [dupeGuru](https://dupeguru.voltaicideas.net/) ([GitHub](https://github.com/arsenetar/dupeguru))
* **dupeGuru** is a classic, battle-tested duplicate finder with great matching algorithms.
* **How Janus differs**: While dupeGuru offers a versatile table view, Janus prioritizes a **rich side-by-side visual photo card interface** built directly for photography collections. Janus includes built-in **1-click NTFS/ext4 hard-linking** (converting duplicates into filesystem hard links to reclaim disk space without breaking file paths) and utilizes a multi-stage 8KB header sampling filter to accelerate photo scanning.

### 🔹 Compared to [Krokiet / Czkawka](https://github.com/qarmin/czkawka)
* **Krokiet** (the modern GUI frontend for Czkawka, written in Rust) is an extremely fast, feature-packed system cleaner capable of finding duplicate files, broken symlinks, and empty directories.
* **How Janus differs**: Krokiet and Czkawka excel as comprehensive system maintenance tools, but their dense table layouts and complex option trees can feel overwhelming when focusing purely on reviewing photo libraries. Janus focuses on a **clean, focused photo gallery grid** with **Lazy On-The-Fly Thumbnail Generation**:
  * Instead of pre-decoding thousands of images into RAM, Janus creates layout widgets instantly (in milliseconds) and **decodes thumbnail pixels from disk exclusively when rows enter the visible scroll viewport**.
  * This keeps RAM usage in low megabytes (rather than gigabytes) even when inspecting libraries with over 100,000 photos, while displaying the first 10 rows on screen immediately.

---

## 🚀 Key Features (v0.5.6)

- 🎚️ **Interactive Similarity Tolerance Slider (dHash Bit Distance)**:
  - Adjust perceptual similarity matching dynamically from **`0` (Exact Bit Hash / Ultra Strict)** to **`15` (High Tolerance / Loose)** with default optimal setting **`4` (Standard Recommended)**.
  - Fully integrated with responsive state toggling (active during Perceptual mode, greyed out during Exact mode) and dynamic localized descriptions across all 12 languages.

- 🌐 **Embedded HD PNG Flag Icons & 12 Languages (i18n)**:
  - Embeds native pixel PNG flag graphics into C++ byte arrays (`include/janus_flags.h`), bypassing Windows font engine limitations to render **HD color flags on both Windows and Linux**:
    - 🇬🇧 **English** *(Featuring UK flag)*
    - 🇮🇹 **Italiano**
    - 🇪🇸 **Español**
    - 🇫🇷 **Français**
    - 🇩🇪 **Deutsch**
    - 🇷🇺 **Русский** (Russian)
    - 🇨🇳 **中文** (Chinese)
    - 🇯🇵 **日本語** (Japanese)
    - 🇰🇷 **한국어** *(Features a custom 50/50 diagonal split combining South Korea Taegeuk and North Korea Red Star)*
    - 🇸🇦 **العربية** (Arabic)
    - 🇷🇴 **Română** (Romanian)
    - 🇵🇹 **Português** (Portuguese)
  - All UI elements, buttons, headers, dialogs, progress formats, and **tooltips** update dynamically based on the active language.

- ↗️ **Right-Aligned Top MenuBar Controls (`setCornerWidget`) with Adaptive Dark Mode**:
  - `⚙️ Settings` and `?` (sober circular Help button) are cleanly aligned on the far right of the top menu bar using native Qt `setCornerWidget`.
  - **Dark Mode Compatibility**: Uses Qt native palette text colors without hardcoding dark hex codes, ensuring crisp white text on Dark Theme and dark gray on Light Theme.
  - **Settings (`⚙️ Settings`) -> Language (`🌐 Language...`)**: Language Dialog with `[x] Use System Language` checkbox and flag dropdown. Saved across launches via `QSettings`.
  - **Help (`?`) -> About Janus (`About Janus`)**: Displays About dialog with App Version (`v0.5.5`), Author (`Leonardo Corato`), Date (`2026-07-24`), License (`MIT`), and repository link.

- 👑 **Guaranteed Master Card Positioning**:
  - The preferred green **`MASTER`** photo is guaranteed to appear as the **very first card on the left (`Position 0`)**.
  - Clicking **`Imposta Master`** on any duplicate photo instantly promotes it as the new group Master and moves its green card to position 0.

- 📂 **Full Filepath Display & Per-Card Action Buttons**:
  - Full target file path displayed underneath each thumbnail with word wrap and hover tooltip.
  - Dedicated **`Link`** (blue), **`Elimina`** (red), and **`Imposta Master`** (gray) buttons per photo card, alongside group action header buttons (**`Crea Link a Tutti i Duplicati`**, **`Elimina Tutti i Duplicati`**).

- ⚡ **Multi-Stage 8KB Header Sampling + SHA-256 Engine**:
  - Groups files by exact file size (`std::unordered_map<uint64_t, vector<FileInfo>>`).
  - Filters out >95% of unique files **without opening disk buffers or calculating heavy hashes**.
  - Performs a fast 8KB header hash check before calculating full SHA-256 signatures only on surviving duplicate candidates.

- 🖼️ **Lazy On-The-Fly Thumbnail Rendering**:
  - Image thumbnails (scaled down to 204x130px) are read from disk **only when scrolled into view**.
  - Eliminates UI freeze during grid generation and reduces RAM usage by over 95%.

- 🔍 **Real-Time Indexing Ticker & Live Row Progress Streaming**:
  - Zero-freeze UI with a live 25ms element counter during Phase 1 directory indexing (`Files examined: 14,890 | Photos found: 1,240`).
  - Explicit row progress stream during grid creation (`Generating row N of M (X%)`).

- 🔗 **Win32 NTFS Hard Link Detection & Network Share Support**:
  - Uses native Win32 `GetFileInformationByHandle` API to accurately detect NTFS hard links (`BY_HANDLE_FILE_INFORMATION.nNumberOfLinks`) and displays **`🔗 LINK`** badges.
  - Seamlessly handles Windows mapped network drives (`P:\...`), UNC shares (`\\server\share`), and system folders without getting trapped in reparse point loops (`QDir::NoSymLinks`).

- 📦 **1-Click Monolithic Windows Standalone Executable**:
  - Includes `build_windows_exe.bat` which packages Qt6 DLLs and dependencies into a single, self-extracting `.exe` (`Janus_v0.5.6_Standalone_Monolithic.exe`) featuring instant startup (<50ms) and custom dual-lens application icons.

---

## 🛠️ Building & Compilation

### Requirements
- **C++20 Compiler** (`g++` >= 10 or `clang++` >= 11)
- **Qt6 Development Libraries** (`Qt6Widgets`, `Qt6Gui`, `Qt6Core`)
- **Make** or **CMake** (>= 3.16)

### 🐧 Linux (Ubuntu / Debian / Arch / CachyOS / Fedora)

```bash
# Clone the repository
git clone https://codeberg.org/leocorx/janus.git
cd janus

# Build using Makefile
make -j$(nproc)

# Run the native Qt6 GUI
./janus_c
```

### 🪟 Windows (MSYS2 / MinGW-w64)

1. Open **MSYS2 MinGW 64-bit** terminal or Windows Command Prompt (CMD).
2. Run the 1-click build script:
   ```cmd
   windows_installer\build_windows_exe.bat
   ```
3. The monolithic standalone executable will be created in `dist\Janus_v0.5.5_Standalone_Monolithic.exe`.

---

## 📄 Command-Line Options

Janus can also be launched with debug logging enabled:

```bash
./janus_c -l    # Generates janus_debug.log in the execution directory
```

---

## 📜 License

Distributed under the **MIT License**. See `LICENSE` for details.

Developed with ❤️ by **Leonardo Corato**.
