#!/usr/bin/env python3
import subprocess
import sys
import json
import urllib.request
import urllib.error
import base64

def main():
    repo_name = "janus"
    codeberg_user = "leocorx"

    # 1. Ask for Codeberg password or access token via Zenity
    zenity_cmd = [
        "zenity", "--password",
        "--title=Creazione Repository Codeberg",
        f"--text=Inserisci la Password o Token API di Codeberg per l'utente '{codeberg_user}':"
    ]

    proc = subprocess.run(zenity_cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        print("[!] Operazione annullata dall'utente.")
        sys.exit(0)

    secret = proc.stdout.strip()
    if not secret:
        subprocess.run(["zenity", "--error", "--text=Password o Token non fornito!"])
        sys.exit(1)

    print(f"[*] Creazione automatica del repository '{repo_name}' su Codeberg (api/v1/user/repos)...")

    # 2. Try POST request with Token header or Basic Auth
    url = "https://codeberg.org/api/v1/user/repos"
    payload = json.dumps({
        "name": repo_name,
        "private": False,
        "description": "High-Performance Native C++20 / Qt6 Duplicate Photo Finder",
        "auto_init": False
    }).encode("utf-8")

    # Try token auth first, fallback to basic auth
    created = False
    error_msg = ""

    for auth_header in [f"token {secret}", f"Basic {base64.b64encode(f'{codeberg_user}:{secret}'.encode()).decode()}"]:
        req = urllib.request.Request(
            url,
            data=payload,
            headers={
                "Content-Type": "application/json",
                "Authorization": auth_header,
                "User-Agent": "Janus-Deploy-Tool"
            },
            method="POST"
        )

        try:
            with urllib.request.urlopen(req) as resp:
                if resp.status in (200, 201):
                    created = True
                    print(f"[OK] Repository '{repo_name}' creato con successo su Codeberg!")
                    break
        except urllib.error.HTTPError as e:
            if e.code == 409:
                # 409 Conflict = Repo already exists! That's fine!
                created = True
                print(f"[OK] Il repository '{repo_name}' esiste già su Codeberg.")
                break
            else:
                error_msg = e.read().decode("utf-8", errors="ignore")

    if not created:
        print(f"[!] Impossibile creare il repository via API Codeberg: {error_msg}")
        subprocess.run(["zenity", "--error", "--title=Errore Creazione Repository", f"--text=Autenticazione Codeberg fallita:\n{error_msg}"])
        sys.exit(1)

    # 3. Perform Git Push
    print("[*] Esecuzione di 'git push -u origin main' verso Codeberg...")
    push_cmd = ["git", "push", "-u", "origin", "main"]
    push_proc = subprocess.run(push_cmd, capture_output=True, text=True, cwd="/home/leo/src/c/janus")

    if push_proc.returncode == 0:
        msg = f"Repository caricato con successo su Codeberg!\n\nLink: https://codeberg.org/{codeberg_user}/{repo_name}"
        print(f"[OK] {msg}")
        subprocess.run(["zenity", "--info", "--title=Caricamento Completato", f"--text={msg}"])
    else:
        err = push_proc.stderr.strip() or push_proc.stdout.strip()
        print(f"[!] Errore durante git push: {err}")
        subprocess.run(["zenity", "--error", "--title=Errore Git Push", f"--text=Impossibile effettuare il push su Codeberg:\n{err}"])
        sys.exit(1)

if __name__ == "__main__":
    main()
