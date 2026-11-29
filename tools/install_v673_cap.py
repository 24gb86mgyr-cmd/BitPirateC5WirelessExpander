#!/usr/bin/env python3
"""Stage-2a compile-only Cap overlay for the disposable WEXP RC2 copy."""
import argparse
import hashlib
import os
import shutil
import subprocess
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
OVERLAY = REPO / "experimental/v673"
BASE = "8a91778e25b699c59f34542d8ea8d405fa7e4020"
PRE = {
    "src/Services/LoRaService.cpp": "ed50e1a7b6556896316ab64cf1d566015ac23c9f",
    "src/Services/LoRaService.h": "ecc14606c9ee84197f15ca7f1f8f973bb82b25c6",
    "lib/SX126x-Arduino/src/boards/mcu/board.cpp": "525cf826d21ddbefd10f91fb9f47aae8c386420f",
    "src/Services/SdService.cpp": "84f71410880d32c4f1fced1b16cd05a628bf4dc0",
}
RC2 = {
    "src/Dispatchers/ActionDispatcher.cpp": "ActionDispatcher.cpp",
    "src/Dispatchers/CommandPolicy.h": "CommandPolicy.h",
    "src/Transformers/TerminalCommandTransformer.cpp": "TerminalCommandTransformer.cpp",
    "src/Models/TerminalCommand.h": "TerminalCommand.h",
}
FILES = ("LoRaService.cpp", "LoRaService.h", "WexpCapSwitch.h")

def blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout", type=Path)
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--check", action="store_true")
    g.add_argument("--apply", action="store_true")
    a = p.parse_args()
    root = a.checkout.resolve()
    if root.name != "BitPirate-v1.8-v673-lora":
        raise ValueError("Only the explicitly named disposable source copy is accepted")
    if subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"]).decode().strip() != BASE:
        raise ValueError("Unexpected upstream HEAD")
    for path, expected in PRE.items():
        if blob((root/path).read_bytes()) != expected:
            raise ValueError("Preimage differs: " + path)
    for path, name in RC2.items():
        if (root/path).read_bytes() != (REPO/"experimental/v68"/name).read_bytes():
            raise ValueError("RC2 overlay differs: " + path)
    api = (root/".pio/libdeps/cardputer-adv/M5Unified/src/utility/I2C_Class.hpp").read_text()
    for token in ("bool readRegister(", "bool writeRegister8(", "getSDA(", "getSCL(", "isEnabled("):
        if token not in api:
            raise ValueError("Installed M5Unified API missing: " + token)
    backup = root.parent/(root.name+"-cap-stage2a-backup")
    dst = root/"src/Services"
    if backup.exists() or (dst/"WexpCapSwitch.h").exists():
        raise ValueError("Existing backup or Cap overlay; do not overwrite")
    old = {name: (dst/name).read_bytes() for name in FILES[:2]}
    new = {name: (OVERLAY/name).read_bytes() for name in FILES}
    if a.check:
        print("PASS: exact LoRa/library and RC2 preimages; installed I2C API present. No writes.")
        return
    backup.mkdir(mode=0o700)
    for name, data in old.items():
        (backup/name).write_bytes(data)
    try:
        for name, data in new.items():
            tmp = dst/(name+".wexp-tmp")
            with tmp.open("xb") as f:
                f.write(data)
            os.replace(tmp, dst/name)
    except BaseException:
        for name, data in old.items():
            (dst/name).write_bytes(data)
        if (dst/"WexpCapSwitch.h").exists():
            (dst/"WexpCapSwitch.h").unlink()
        raise
    for name, data in new.items():
        if (dst/name).read_bytes() != data:
            raise ValueError("Readback differs: "+name)
    print("Installed Stage 2a source overlay. Compile only; DO NOT FLASH.")
    print("Original LoRa sources:", backup)

if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        raise SystemExit("STOP: "+str(e))
