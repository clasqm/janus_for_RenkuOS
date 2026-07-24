#!/usr/bin/env python3
import subprocess
import sys
import os
import re

def list_remote_dir(server_share, auth_str, remote_path):
    cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"cd \"{remote_path}\"; ls"]
    res = subprocess.run(cmd, capture_output=True, text=True)
    items = []
    for line in res.stdout.splitlines():
        line = line.strip()
        # smbclient output line parsing
        match = re.match(r"^(\S.*?)\s+([A-ZHDSRN]+)\s+(\d+)\s+(.+)$", line)
        if match:
            name, attr, size, dt = match.groups()
            name = name.strip()
            if name not in [".", ".."]:
                is_dir = 'D' in attr
                items.append((name, is_dir))
    return items

def delete_smb_recursive(server_share, auth_str, remote_path):
    print(f"[*] Inspecting directory: {remote_path}")
    items = list_remote_dir(server_share, auth_str, remote_path)
    for name, is_dir in items:
        child_path = f"{remote_path}\\{name}"
        if is_dir:
            delete_smb_recursive(server_share, auth_str, child_path)
        else:
            print(f"   [-] Deleting file: {child_path}")
            del_cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"del \"{child_path}\""]
            subprocess.run(del_cmd, capture_output=True)
    print(f"   [x] Removing directory: {remote_path}")
    rm_cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"rmdir \"{remote_path}\""]
    subprocess.run(rm_cmd, capture_output=True)

def main():
    zenity_cmd = [
        "zenity", "--password", "--username",
        "--title=FORCE RECURSIVE DELETE \\\\ts1\\C$\\src\\janus",
        "--text=Enter Username and Password to access \\\\ts1\\C$:"
    ]
    
    proc = subprocess.run(zenity_cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        print("[!] Operation cancelled by user.")
        sys.exit(0)

    raw_credentials = proc.stdout.strip()
    if "|" not in raw_credentials:
        subprocess.run(["zenity", "--error", "--text=Invalid credentials!"])
        sys.exit(1)

    username, password = raw_credentials.split("|", 1)
    auth_str = f"{username}%{password}"
    server_share = "//ts1/C$"

    print(f"[*] Testing SMB connection to {server_share}...")
    test_cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", "ls"]
    test_proc = subprocess.run(test_cmd, capture_output=True, text=True)
    if test_proc.returncode != 0:
        err_msg = test_proc.stderr.strip() or test_proc.stdout.strip()
        print(f"[!] SMB Authentication Failed: {err_msg}")
        subprocess.run(["zenity", "--error", "--title=Authentication Error", f"--text=Failed to authenticate on {server_share}:\n{err_msg}"])
        sys.exit(1)

    print("[OK] SMB Authentication successful!")
    
    # 1. DELETION PHASE
    delete_smb_recursive(server_share, auth_str, "src\\janus")

    # Double check if src\janus still exists
    ver_cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", "cd src; ls janus"]
    ver_proc = subprocess.run(ver_cmd, capture_output=True, text=True)
    if "NT_STATUS_OBJECT_NAME_NOT_FOUND" in ver_proc.stderr or "NT_STATUS_OBJECT_NAME_NOT_FOUND" in ver_proc.stdout or "NO_SUCH_FILE" in ver_proc.stderr:
        print("\n✅ CONFIRMED: C:\\src\\janus was COMPLETELY DELETED from TS1!")
    else:
        print(f"\n[!] Verification status: {ver_proc.stdout.strip() or ver_proc.stderr.strip()}")

    # 2. RECREATION PHASE
    print("\n[*] Recreating directory C:\\src\\janus...")
    subprocess.run(["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", "mkdir src"], capture_output=True)
    subprocess.run(["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", "mkdir src\\janus"], capture_output=True)

    # 3. UPLOAD PHASE
    local_base = "/home/leo/src/c/janus"
    remote_base = "src\\janus"

    print(f"[*] Uploading fresh Janus v0.5.9 files to {server_share}\\{remote_base}...")
    uploaded_count = 0

    for root, dirs, files in os.walk(local_base):
        dirs[:] = [d for d in dirs if d not in ["build_win64", ".git", "dist"]]
        
        rel_dir = os.path.relpath(root, local_base)
        if rel_dir == ".":
            remote_dir = remote_base
        else:
            remote_dir = f"{remote_base}\\{rel_dir}".replace("/", "\\")

        subprocess.run(["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"mkdir \"{remote_dir}\""], capture_output=True)

        for d in dirs:
            r_subdir = f"{remote_dir}\\{d}"
            subprocess.run(["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"mkdir \"{r_subdir}\""], capture_output=True)

        for f in files:
            if f.endswith(".o") or f == "moc_janus_gui.cpp" or f == "janus_c":
                continue

            local_file = os.path.join(root, f)
            put_cmd = ["smbclient", "-s", "/dev/null", server_share, "-U", auth_str, "-c", f"cd \"{remote_dir}\"; put \"{local_file}\" \"{f}\""]
            res = subprocess.run(put_cmd, capture_output=True, text=True)
            if res.returncode == 0:
                uploaded_count += 1
                print(f"   [+] Copied: {rel_dir}/{f}")
            else:
                print(f"   [!] Error copying {f}: {res.stderr.strip()}")

    print(f"\n🎉 SUCCESS: Uploaded {uploaded_count} fresh v0.5.9 files to \\\\ts1\\C$\\src\\janus!")
    subprocess.run(["zenity", "--info", "--title=Clean Upload Complete v0.5.9", f"--text=C:\\src\\janus WAS TOTALLY WIPED AND RE-UPLOADED WITH v0.5.9!\n\nFiles transferred: {uploaded_count}"])

if __name__ == "__main__":
    main()
