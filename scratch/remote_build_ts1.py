#!/usr/bin/env python3
import subprocess
import sys
import os

def main():
    zenity_cmd = [
        "zenity", "--password", "--username",
        "--title=Remote Compilation on TS1",
        "--text=Enter Username and Password to trigger remote compilation on \\\\ts1:"
    ]

    proc = subprocess.run(zenity_cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        print("[!] Cancelled by user.")
        sys.exit(0)

    raw_credentials = proc.stdout.strip()
    if "|" not in raw_credentials:
        sys.exit(1)

    username, password = raw_credentials.split("|", 1)
    
    if "\\" in username:
        domain, user_name = username.split("\\", 1)
        target_auth = f"{domain}/{user_name}:{password}@ts1"
    else:
        target_auth = f"{username}:{password}@ts1"

    smb_auth = f"{username}%{password}"
    server_share = "//ts1/C$"

    print(f"[*] WMI Connection to TS1 to run build_windows_exe.bat...")
    
    remote_cmd = "cmd.exe /c C:\\src\\janus\\windows_installer\\build_windows_exe.bat"
    wmiexec_path = os.path.expanduser("~/.local/bin/wmiexec.py")
    
    exec_cmd = ["python3", wmiexec_path, target_auth, remote_cmd]
    print(f"[*] Starting batch compilation script on TS1...")
    
    wmi_proc = subprocess.run(exec_cmd, capture_output=True, text=True)
    print("=== WMIEXEC OUTPUT ===")
    print(wmi_proc.stdout)
    if wmi_proc.stderr:
        print("=== STDERR ===", wmi_proc.stderr)

    print("[*] Checking and downloading v0.5.9 executable from TS1...")
    os.makedirs("/home/leo/src/c/janus/build", exist_ok=True)
    local_target = "/home/leo/src/c/janus/build/Janus_v0.5.9_Standalone_Monolithic.exe"

    get_cmd = ["smbclient", server_share, "-U", smb_auth, "-c", f"cd src/janus/dist; get Janus_v0.5.9_Standalone_Monolithic.exe \"{local_target}\""]
    res = subprocess.run(get_cmd, capture_output=True, text=True)

    if os.path.exists(local_target) and os.path.getsize(local_target) > 0:
        print(f"[OK] Download successful: {local_target} ({os.path.getsize(local_target)} bytes)")
        subprocess.run(["zenity", "--info", "--title=Remote Compilation Complete", f"--text=Windows v0.5.9 executable compiled on TS1 and downloaded successfully!\nSize: {os.path.getsize(local_target)} bytes"])
    else:
        print(f"[!] Error retrieving binary: {res.stderr.strip() or res.stdout.strip()}")
        subprocess.run(["zenity", "--error", "--title=Remote Compilation Error", f"--text=Failed to retrieve Janus_v0.5.9_Standalone_Monolithic.exe from TS1:\n{res.stderr.strip()}"])

if __name__ == "__main__":
    main()
