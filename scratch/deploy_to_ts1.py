#!/usr/bin/env python3
import subprocess
import sys
import os

def clean_remote_janus_wmi_and_smb(server_share, auth_str, username, password):
    print("[*] STEP 1: Deleting C:\\src\\janus on TS1 via WMI (rmdir /s /q)...")
    if "\\" in username:
        domain, user_name = username.split("\\", 1)
        target_auth = f"{domain}/{user_name}:{password}@ts1"
    else:
        target_auth = f"{username}:{password}@ts1"

    wmiexec_path = os.path.expanduser("~/.local/bin/wmiexec.py")
    if os.path.exists(wmiexec_path):
        del_cmd = ["python3", wmiexec_path, target_auth, "cmd.exe /c rmdir /s /q C:\\src\\janus"]
        res_wmi = subprocess.run(del_cmd, capture_output=True, text=True)
        print(f" -> WMI rmdir output: {res_wmi.stdout.strip()}")

    print("[*] STEP 2: Cleaning remaining files via SMB...")
    # List remote files to delete them individually if WMI didn't wipe them
    ls_cmd = ["smbclient", server_share, "-U", auth_str, "-c", "recurse ON; ls src/janus/*"]
    ls_proc = subprocess.run(ls_cmd, capture_output=True, text=True)
    
    # Try deleting files and rmdir
    subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", "recurse ON; prompt OFF; cd src; rmdir /s /q janus"], capture_output=True)
    subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", "cd src; rmdir janus"], capture_output=True)

def main():
    zenity_cmd = [
        "zenity", "--password", "--username",
        "--title=FORCE DELETE and Re-upload \\\\ts1\\C$\\src\\janus",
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
    if not username:
        subprocess.run(["zenity", "--error", "--text=Username not provided!"])
        sys.exit(1)

    auth_str = f"{username}%{password}"
    server_share = "//ts1/C$"
    print(f"[*] SMB Connection to {server_share} as user: {username}")

    test_cmd = ["smbclient", server_share, "-U", auth_str, "-c", "ls"]
    test_proc = subprocess.run(test_cmd, capture_output=True, text=True)

    if test_proc.returncode != 0:
        err_msg = test_proc.stderr.strip() or test_proc.stdout.strip() or "Failed to authenticate on SMB server."
        print(f"[!] SMB Authentication Error: {err_msg}")
        subprocess.run(["zenity", "--error", "--title=SMB Auth Error", f"--text=Access to {server_share} failed:\n{err_msg}"])
        sys.exit(1)

    print("[OK] SMB Authentication successful!")

    # 1. FORCE DELETE REMOTE FOLDER
    clean_remote_janus_wmi_and_smb(server_share, auth_str, username, password)

    # 2. FORCE RECREATE \\ts1\C$\src AND \\ts1\C$\src\janus FOLDERS
    print("[*] Recreating empty C:\\src and C:\\src\\janus on TS1...")
    subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", "mkdir src"], capture_output=True)
    subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", "mkdir src\\janus"], capture_output=True)
    subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", "cd src; mkdir janus"], capture_output=True)

    # 3. Upload local /home/leo/src/c/janus recursively
    local_base = "/home/leo/src/c/janus"
    remote_base = "src/janus"

    print(f"[*] Uploading fresh Janus v0.5.7 from {local_base} to {server_share}/{remote_base}...")
    uploaded_files = 0

    for root, dirs, files in os.walk(local_base):
        dirs[:] = [d for d in dirs if d not in ["build_win64", ".git", "dist"]]
        
        rel_dir = os.path.relpath(root, local_base)
        if rel_dir == ".":
            remote_dir = remote_base
        else:
            remote_dir = f"{remote_base}/{rel_dir}".replace("/", "\\")

        subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", f"mkdir \"{remote_dir}\""], capture_output=True)

        for d in dirs:
            r_subdir = f"{remote_dir}\\{d}"
            subprocess.run(["smbclient", server_share, "-U", auth_str, "-c", f"mkdir \"{r_subdir}\""], capture_output=True)

        for f in files:
            if f.endswith(".o") or f == "moc_janus_gui.cpp" or f == "janus_c":
                continue

            local_file = os.path.join(root, f)
            put_cmd = ["smbclient", server_share, "-U", auth_str, "-c", f"cd \"{remote_dir}\"; put \"{local_file}\" \"{f}\""]
            res = subprocess.run(put_cmd, capture_output=True, text=True)
            if res.returncode == 0:
                uploaded_files += 1
                print(f" -> Copied: {rel_dir}/{f}")
            else:
                print(f" [!] Copy error for file {f}: {res.stderr.strip() or res.stdout.strip()}")

    # Verify remote listing
    ver_cmd = ["smbclient", server_share, "-U", auth_str, "-c", "cd src/janus; ls"]
    ver_proc = subprocess.run(ver_cmd, capture_output=True, text=True)
    print("=== VERIFIED REMOTE C:\\src\\janus LISTING ===")
    print(ver_proc.stdout)

    success_msg = f"C:\\src\\janus on TS1 WAS FORCIBLY DELETED AND RECREATED WITH v0.5.6!\n\nTotal files uploaded: {uploaded_files}"
    print(f"[OK] {success_msg}")
    subprocess.run(["zenity", "--info", "--title=Deploy Complete v0.5.6", f"--text={success_msg}"])

if __name__ == "__main__":
    main()
