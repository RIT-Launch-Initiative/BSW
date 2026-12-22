#!/usr/bin/env python3
"""Set up, build and flash the balloon software on Windows, macOS or Linux.

Run `python bsw.py` for a menu, or `python bsw.py flash` to skip it.
Only needs Python 3. PlatformIO is installed automatically the first time.
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
VENV = ROOT / ".venv"
BOARD_ENV = "adafruit_itsybitsy_m0"
UF2_FILE = ROOT / ".pio" / "build" / BOARD_ENV / "firmware.uf2"
PLATFORMIO_VERSION = "6.2.0"
UPLOAD_TOOL = "platformio/tool-bossac@~1.10700.0"

FLASH_HELP = """
Could not flash the board. Try these in order:
  1. Use a USB cable that carries data. Many only charge.
  2. Close anything using the serial port (serial monitor, Arduino IDE).
  3. Double-tap the reset button. A drive called ITSYBOOT should show up.
     Then run flash again, it will copy the firmware to that drive.
"""

LINUX_HELP = """  4. If you see "Permission denied", allow your user to use serial ports,
     then log out and back in:
       sudo usermod -aG dialout $USER     (Arch: use uucp instead of dialout)
"""


def venv_program(folder, name):
    if os.name == "nt":
        return folder / "Scripts" / f"{name}.exe"
    return folder / "bin" / name


def find_platformio():
    on_path = shutil.which("pio") or shutil.which("platformio")
    if on_path:
        return on_path
    for folder in (Path.home() / ".platformio" / "penv", VENV):
        program = venv_program(folder, "pio")
        if program.exists():
            return str(program)
    return None


def install_platformio():
    print("Installing PlatformIO into .venv (only needed once)...")
    try:
        subprocess.run([sys.executable, "-m", "venv", str(VENV)], check=True)
        subprocess.run([str(venv_program(VENV, "python")), "-m", "pip", "install",
                        "--quiet", f"platformio=={PLATFORMIO_VERSION}"], check=True)
    except subprocess.CalledProcessError:
        sys.exit("Could not install PlatformIO. Check your internet connection.\n"
                 "On Ubuntu/Debian you may also need: sudo apt install python3-venv")
    return str(venv_program(VENV, "pio"))


def pio(*args):
    program = find_platformio() or install_platformio()
    return subprocess.run([program, *args], cwd=ROOT).returncode


def mounted_drives():
    if os.name == "nt":
        return [Path(f"{letter}:\\") for letter in "DEFGHIJKLMNOPQRSTUVWXYZ"]
    drives = []
    for pattern in ("/Volumes/*", "/media/*", "/media/*/*", "/run/media/*/*", "/mnt/*"):
        drives += Path("/").glob(pattern[1:])
    return drives


def find_bootloader_drive():
    for drive in mounted_drives():
        try:
            if "SAMD21" in (drive / "INFO_UF2.TXT").read_text(errors="ignore"):
                return drive
        except OSError:
            continue
    return None


def setup():
    code = pio("pkg", "install", "-e", BOARD_ENV)
    if code == 0:
        # Normally downloaded on the first upload, which fails without internet
        code = pio("pkg", "install", "-g", "-t", UPLOAD_TOOL)
    if code == 0:
        print("\nSetup done. Next: plug in the board and run flash.")
    return code


def build():
    code = pio("run", "-e", BOARD_ENV)
    if code == 0:
        print(f"\nFirmware ready: {UF2_FILE}")
    return code


def flash():
    code = build()
    if code != 0:
        return code

    drive = find_bootloader_drive()
    if drive:
        print(f"Copying firmware to {drive}")
        try:
            # copyfile only copies the contents, the bootloader drive rejects metadata
            shutil.copyfile(UF2_FILE, drive / UF2_FILE.name)
        except OSError as error:
            print(f"Copy failed: {error}\n{FLASH_HELP}")
            return 1
    elif pio("run", "-e", BOARD_ENV, "-t", "upload") != 0:
        print(FLASH_HELP + (LINUX_HELP if sys.platform.startswith("linux") else ""))
        return 1

    print("\nFlashed! Run monitor to check that it boots.")
    return 0


def monitor():
    print("Press Ctrl+C to stop.")
    return pio("device", "monitor", "-e", BOARD_ENV)


def test():
    return pio("test", "-e", "native")


COMMANDS = {
    "setup": (setup, "Download everything needed to build (do this with internet)"),
    "build": (build, "Build the firmware"),
    "flash": (flash, "Build and put the firmware on the board"),
    "monitor": (monitor, "Show live output from the board"),
    "test": (test, "Run the unit tests (needs a C++ compiler)"),
}


def menu():
    names = list(COMMANDS)
    while True:
        print("\nBalloon Software")
        for i, name in enumerate(names, 1):
            print(f"  {i}. {name:<8} {COMMANDS[name][1]}")
        print("  q. quit")
        try:
            choice = input("> ").strip().lower()
        except EOFError:
            return 0
        if choice in ("q", "quit"):
            return 0
        if choice.isdigit() and 1 <= int(choice) <= len(names):
            choice = names[int(choice) - 1]
        if choice in COMMANDS:
            COMMANDS[choice][0]()
        else:
            print("Pick a number from the list.")


def main():
    parser = argparse.ArgumentParser(
        description="Set up, build and flash the balloon software",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="\n".join(f"  {name:<8} {text}" for name, (_, text) in COMMANDS.items()))
    parser.add_argument("command", nargs="?", choices=COMMANDS, help="leave out for a menu")
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)  # Keep our output in order with PlatformIO's
    try:
        return COMMANDS[args.command][0]() if args.command else menu()
    except KeyboardInterrupt:
        print()
        return 130


if __name__ == "__main__":
    sys.exit(main())
