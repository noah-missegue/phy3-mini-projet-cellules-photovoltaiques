# Script PlatformIO (extra_scripts) : sous WSL, rattache automatiquement le port
# USB "UART" de l'ESP32-S3 à Linux avant un Upload ou un Monitor.
# Sous Windows/Linux natif, il ne fait rien.
import glob
import re
import subprocess
import sys
import time

Import("env")  # noqa: F821  (fourni par PlatformIO)

USBIPD = "/mnt/c/Program Files/usbipd-win/usbipd.exe"
# Puces USB-série du port UART : CP210x (Silicon Labs) ou CH343/CH340 (WCH)
PUCES = ("10c4:ea60", "1a86:55d3", "1a86:7523", "1a86:55d4")


def sous_wsl():
    try:
        with open("/proc/version") as f:
            return "microsoft" in f.read().lower()
    except OSError:
        return False


def ports():
    return glob.glob("/dev/ttyUSB*") + glob.glob("/dev/ttyACM*")


def usbipd(*args):
    return subprocess.run([USBIPD, *args], capture_output=True, text=True)


def rattacher():
    liste = usbipd("list").stdout.replace("\r", "")
    ligne = next(
        (l for l in liste.splitlines()
         if re.match(r"^[0-9-]+\s", l) and any(p in l.lower() for p in PUCES)),
        None,
    )
    if ligne is None:
        print("\n*** Port UART introuvable.")
        if "303a:" in liste.lower():
            print("*** La carte est branchée sur le port USB natif (marqué USB).")
        print("*** -> Brancher le câble sur le port USB-C marqué UART (ou COM), puis relancer.\n")
        sys.exit(1)

    busid = ligne.split()[0]
    if "Attached" in ligne:
        return

    if "Not shared" in ligne:
        print("Partage du port UART (fenêtre administrateur Windows à accepter)...")
        subprocess.run([
            "powershell.exe", "-NoProfile", "-Command",
            "Start-Process 'C:\\Program Files\\usbipd-win\\usbipd.exe' "
            f"-ArgumentList 'bind','--busid','{busid}' -Verb RunAs -Wait",
        ])

    print(f"Rattachement du port UART (BUSID {busid}) à WSL...")
    avant = set(ports())
    r = usbipd("attach", "--wsl", "--busid", busid)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        sys.exit(1)
    # Attendre que le port série apparaisse côté Linux
    for _ in range(20):
        if set(ports()) - avant:
            break
        time.sleep(0.5)
    time.sleep(1)


cibles = set(COMMAND_LINE_TARGETS)  # noqa: F821
if sous_wsl() and cibles & {"upload", "monitor", "uploadfs"}:
    rattacher()
