#!/usr/bin/env python3
"""
Janus AppImage Package Builder
"""

import os
import sys
import shutil
import subprocess

VERSION = "0.5.8"
SRC_BASE = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
BUILD_DIR = os.path.join(SRC_BASE, "build")
BINARY_PATH = os.path.join(BUILD_DIR, "janus_cachyos_x86_64")
ICON_PATH = os.path.join(SRC_BASE, "src", "flags", "gb.png")
DESKTOP_PATH = os.path.join(SRC_BASE, "packaging", "deb", "janus.desktop")
APPIMAGE_OUTPUT = os.path.join(BUILD_DIR, f"Janus-{VERSION}-x86_64.AppImage")

def build_appimage():
    print("[*] Creating AppDir structure for AppImage...")
    appdir = os.path.join(BUILD_DIR, "AppDir")
    if os.path.exists(appdir):
        shutil.rmtree(appdir)

    os.makedirs(os.path.join(appdir, "usr", "bin"), exist_ok=True)
    os.makedirs(os.path.join(appdir, "usr", "lib"), exist_ok=True)

    # 1. Copy binary, desktop, icon
    shutil.copy(BINARY_PATH, os.path.join(appdir, "usr", "bin", "janus"))
    shutil.copy(DESKTOP_PATH, os.path.join(appdir, "janus.desktop"))
    shutil.copy(ICON_PATH, os.path.join(appdir, "janus.png"))

    # 2. Write AppRun
    apprun_path = os.path.join(appdir, "AppRun")
    apprun_content = """#!/bin/sh
HERE="$(dirname "$(readlink -f "${0}")")"
export PATH="${HERE}/usr/bin:${PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib:${LD_LIBRARY_PATH}"
exec "${HERE}/usr/bin/janus" "$@"
"""
    with open(apprun_path, "w") as f:
        f.write(apprun_content)
    os.chmod(apprun_path, 0o755)

    # 3. Run appimagetool
    print("[*] Running appimagetool to build standalone Janus AppImage...")
    env = os.environ.copy()
    env["ARCH"] = "x86_64"

    cmd = ["/tmp/appimagetool", appdir, APPIMAGE_OUTPUT]
    subprocess.run(cmd, check=True, env=env)

    shutil.rmtree(appdir)
    os.chmod(APPIMAGE_OUTPUT, 0o755)
    print(f"[OK] AppImage built successfully: {APPIMAGE_OUTPUT} ({os.path.getsize(APPIMAGE_OUTPUT)} bytes)")

if __name__ == "__main__":
    if not os.path.exists("/tmp/appimagetool"):
        print("[!] /tmp/appimagetool missing.")
        sys.exit(1)
    build_appimage()
