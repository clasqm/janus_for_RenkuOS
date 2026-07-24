#!/usr/bin/env python3
import subprocess
import sys
import os

def main():
    zenity_cmd = [
        "zenity", "--password", "--username",
        "--title=Download Windows Executable v0.5.9 from \\\\ts1\\C$",
        "--text=Enter Username and Password to download Janus_v0.5.9_Standalone_Monolithic.exe from \\\\ts1\\C$:"
    ]

    proc = subprocess.run(zenity_cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        print("[!] Cancelled by user.")
        sys.exit(0)

    raw_credentials = proc.stdout.strip()
    if "|" not in raw_credentials:
        sys.exit(1)

    username, password = raw_credentials.split("|", 1)
    auth_str = f"{username}%{password}"
    server_share = "//ts1/C$"

    os.makedirs("/home/leo/src/c/janus/build", exist_ok=True)
    local_target = "/home/leo/src/c/janus/build/Janus_v0.5.9_Standalone_Monolithic.exe"

    print(f"[*] Connecting to {server_share} to download Windows v0.5.9 executable...")
    get_cmd = ["smbclient", server_share, "-s", "/dev/null", "-U", auth_str, "-c", f"cd src/janus/dist; get Janus_v0.5.9_Standalone_Monolithic.exe \"{local_target}\""]
    res = subprocess.run(get_cmd, capture_output=True, text=True)

    if os.path.exists(local_target) and os.path.getsize(local_target) > 0:
        print(f"[OK] Download successful: {local_target} ({os.path.getsize(local_target)} bytes)")
        subprocess.run(["zenity", "--info", "--title=Download Complete", f"--text=Janus_v0.5.9_Standalone_Monolithic.exe downloaded successfully!\nSize: {os.path.getsize(local_target)} bytes"])
    else:
        print(f"[!] Unable to download executable: {res.stderr.strip() or res.stdout.strip()}")
        subprocess.run(["zenity", "--error", "--title=Download Error", f"--text=Failed to download v0.5.9 executable from TS1:\n{res.stderr.strip()}"])

if __name__ == "__main__":
    main()
