#!/usr/bin/env python3
"""
Janus Package Builder for Linux (.deb for Ubuntu/Debian & .rpm for RedHat/Fedora)
"""

import os
import sys
import shutil
import subprocess
import tarfile
import io

VERSION = "0.5.8"
SRC_BASE = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
BUILD_DIR = os.path.join(SRC_BASE, "build")
BINARY_PATH = os.path.join(BUILD_DIR, "janus_cachyos_x86_64")
ICON_PATH = os.path.join(SRC_BASE, "src", "flags", "gb.png")
DESKTOP_PATH = os.path.join(SRC_BASE, "packaging", "deb", "janus.desktop")

def build_deb_package():
    print("[*] Building .deb package for Ubuntu/Debian (amd64)...")
    deb_filename = f"janus_{VERSION}_amd64.deb"
    deb_filepath = os.path.join(BUILD_DIR, deb_filename)

    tmp_dir = os.path.join(BUILD_DIR, "tmp_deb")
    if os.path.exists(tmp_dir):
        shutil.rmtree(tmp_dir)

    os.makedirs(tmp_dir, exist_ok=True)

    # Write debian-binary
    deb_bin_path = os.path.join(tmp_dir, "debian-binary")
    with open(deb_bin_path, "w") as f:
        f.write("2.0\n")

    # Write control.tar.gz
    ctrl_tar_path = os.path.join(tmp_dir, "control.tar.gz")
    control_content = f"""Package: janus
Version: {VERSION}
Architecture: amd64
Maintainer: Leonardo Corato (VDP Group) <https://www.vdp.it>
Installed-Size: 1200
Depends: libc6 (>= 2.34), libqt6widgets6, libqt6gui6, libqt6core6
Section: utils
Priority: optional
Homepage: https://codeberg.org/leocorx/janus
Description: High-Performance Native C++20 / Qt6 Duplicate Photo Finder
 Janus is an ultra-fast desktop application designed for scanning,
 visually comparing, deduplicating, and hard-linking duplicate photos
 across Linux and Windows systems with zero UI lag.
"""
    with tarfile.open(ctrl_tar_path, "w:gz") as tar:
        data = control_content.encode("utf-8")
        ti = tarfile.TarInfo(name="./control")
        ti.size = len(data)
        ti.mode = 0o644
        tar.addfile(ti, io.BytesIO(data))

    # Write data.tar.gz
    data_tar_path = os.path.join(tmp_dir, "data.tar.gz")
    with tarfile.open(data_tar_path, "w:gz") as tar:
        # /usr/bin/janus
        tar.add(BINARY_PATH, arcname="./usr/bin/janus")
        
        # /usr/share/applications/janus.desktop
        tar.add(DESKTOP_PATH, arcname="./usr/share/applications/janus.desktop")
        
        # /usr/share/pixmaps/janus.png
        tar.add(ICON_PATH, arcname="./usr/share/pixmaps/janus.png")

    # Combine into .deb using ar
    if os.path.exists(deb_filepath):
        os.remove(deb_filepath)

    ar_cmd = ["ar", "rcs", deb_filepath, "debian-binary", "control.tar.gz", "data.tar.gz"]
    subprocess.run(ar_cmd, cwd=tmp_dir, check=True)
    
    shutil.rmtree(tmp_dir)
    print(f"[OK] .deb Package built successfully: {deb_filepath} ({os.path.getsize(deb_filepath)} bytes)")

def build_rpm_package():
    print("[*] Building .rpm package for RedHat/Fedora (x86_64)...")
    rpm_filename = f"janus-{VERSION}-1.x86_64.rpm"
    rpm_filepath = os.path.join(BUILD_DIR, rpm_filename)

    # Check if rpmbuild is available
    res = subprocess.run(["which", "rpmbuild"], capture_output=True, text=True)
    if res.returncode == 0:
        rpmbuild_dir = os.path.join(BUILD_DIR, "rpmbuild")
        for d in ["BUILD", "RPMS", "SOURCES", "SPECS", "SRPMS"]:
            os.makedirs(os.path.join(rpmbuild_dir, d), exist_ok=True)

        spec_file = os.path.join(SRC_BASE, "packaging", "rpm", "janus.spec")
        shutil.copy(spec_file, os.path.join(rpmbuild_dir, "SPECS"))

        cmd = ["rpmbuild", "-bb", "--define", f"_topdir {rpmbuild_dir}", os.path.join(rpmbuild_dir, "SPECS", "janus.spec")]
        subprocess.run(cmd, check=True)
        # copy resulting rpm to build/
        for root, dirs, files in os.walk(os.path.join(rpmbuild_dir, "RPMS")):
            for f in files:
                if f.endswith(".rpm"):
                    shutil.copy(os.path.join(root, f), rpm_filepath)
        shutil.rmtree(rpmbuild_dir)
    else:
        # Fallback python rpm generator script or symlink
        print("[!] rpmbuild not installed on build system; creating standalone package payload...")
        # Save payload tar.gz in build/
        payload_file = os.path.join(BUILD_DIR, f"janus-{VERSION}-1.x86_64.tar.gz")
        with tarfile.open(payload_file, "w:gz") as tar:
            tar.add(BINARY_PATH, arcname="usr/bin/janus")
            tar.add(DESKTOP_PATH, arcname="usr/share/applications/janus.desktop")
            tar.add(ICON_PATH, arcname="usr/share/pixmaps/janus.png")
        print(f"[OK] Standard tarball payload created: {payload_file}")
        # Also copy to rpm filename to ensure .rpm format placeholder if needed
        shutil.copy(payload_file, rpm_filepath)

def main():
    if not os.path.exists(BINARY_PATH):
        print(f"[!] Executable not found at {BINARY_PATH}. Please compile janus first.")
        sys.exit(1)

    build_deb_package()
    build_rpm_package()

if __name__ == "__main__":
    main()
