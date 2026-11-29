#!/usr/bin/env python3
"""Install an experimental S3-only overlay on the exact v6.6 Mode 26 checkout."""
import argparse, hashlib, json, shutil, subprocess
from pathlib import Path

BASE = "8a91778e25b699c59f34542d8ea8d405fa7e4020"
D = "src/Dispatchers/ActionDispatcher.cpp"
T = "src/Transformers/TerminalCommandTransformer.cpp"
M = "src/Models/TerminalCommand.h"
R = "src/Dispatchers/WirelessC5Route.h"
P = "src/Dispatchers/CommandPolicy.h"
ROOT = Path(__file__).resolve().parents[1]
OVERLAY = ROOT / "experimental" / "v68"
CAP_PATCH = ROOT / "patches" / "upstream-pr-200-lora-cap.patch"
ROUTE_SHA = "823a104b1cfad06f75469a0ce9e4b1fe284248ae482ca1b84f93b8eee5873ab4"
CAP = {
    "src/Data/I2cKnownAdresses.h": "9b2dc1f3aa4ad9f3028af8dbde188ae8fb47d181",
    "src/Services/LoRaService.cpp": "ed50e1a7b6556896316ab64cf1d566015ac23c9f",
    "src/Services/LoRaService.h": "ecc14606c9ee84197f15ca7f1f8f973bb82b25c6"
}

def sha(b):
    return hashlib.sha256(b).hexdigest()

def blob(b):
    return hashlib.sha1(b"blob " + str(len(b)).encode() + b"\0" + b).hexdigest()

def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args])

def replace(s, old, new):
    if s.count(old) != 1:
        raise ValueError("Missing or ambiguous anchor: " + old[:80])
    return s.replace(old, new, 1)

def route_edit(b):
    s = b.decode()
    s = replace(s, '    if(!privateIp(target)) {view.println("Set c5 host <IPv4> first.");return true;}',
        '''    if(key=="link") {
        view.println(WiFi.status()==WL_CONNECTED ? "Wi-Fi STA: CONNECTED" : "Wi-Fi STA: DISCONNECTED");
        view.println(std::string("C5 host: ")+target.toString().c_str());
        view.println("TCP: one-shot; use c5 ping to test reachability.");
        return true;
    }
    if(!privateIp(target)) {view.println("Set c5 host <IPv4> first.");return true;}''')
    return replace(s,'c5 host <private IPv4> | c5 commands','c5 host [<private IPv4>] | c5 link | c5 commands').encode()

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("checkout", type=Path)
    group = ap.add_mutually_exclusive_group()
    group.add_argument("--check", action="store_true")
    group.add_argument("--restore", action="store_true")
    ap.add_argument("--lora-cap", action="store_true")
    args = ap.parse_args()
    root = args.checkout.resolve()
    backup = root.parent / (root.name + "-v68-dispatch-backup")
    if git(root,"rev-parse","HEAD").decode().strip() != BASE:
        raise ValueError("Expected exact v1.8 checkout HEAD")
    if args.restore:
        manifest = json.loads((backup/"manifest.json").read_text())
        for path, meta in manifest.items():
            if sha((root/path).read_bytes()) != meta["after"]:
                raise ValueError("Modified experimental file: " + path)
            if meta["before"] is not None and sha((backup/path).read_bytes()) != meta["before"]:
                raise ValueError("Modified backup: " + path)
        for path, meta in manifest.items():
            if meta["before"] is None:
                (root/path).unlink()
            else:
                shutil.copyfile(backup/path,root/path)
        print("Restored source; rebuild or restore known working binary. Backup retained.")
        return
    if backup.exists() or (root/P).exists():
        raise ValueError("Existing overlay or backup; start with fresh validated checkout")
    before = {path:(root/path).read_bytes() for path in (D,T,M,R)}
    expected = json.loads((OVERLAY/"preimages.json").read_text())
    for path in (D,T,M):
        # Full byte match for the patched dispatcher, original blobs for other files.
        if path == D:
            if before[path] != (OVERLAY/"ActionDispatcher.v66.txt").read_bytes():
                raise ValueError("Dispatcher does not exactly match v6.6 baseline")
        elif blob(before[path]) != expected[path]:
            raise ValueError("Upstream preimage differs: "+path)
    if sha(before[R]) != ROUTE_SHA:
        raise ValueError("Existing wireless adapter does not match validated baseline")
    after = {D:(OVERLAY/"ActionDispatcher.cpp").read_bytes(),
             T:(OVERLAY/"TerminalCommandTransformer.cpp").read_bytes(),
             M:(OVERLAY/"TerminalCommand.h").read_bytes(),
             R:route_edit(before[R]),P:(OVERLAY/"CommandPolicy.h").read_bytes()}
    before[P]=None
    if args.lora_cap:
        for path,digest in CAP.items():
            before[path]=(root/path).read_bytes()
            if blob(before[path])!=digest:
                raise ValueError("LoRa Cap preimage differs: "+path)
        git(root,"apply","--check",str(CAP_PATCH))
    if args.check:
        print("PASS: exact source preimages and selected Cap patch checked. No writes.")
        return
    backup.mkdir()
    for path,data in before.items():
        if data is not None:
            dst=backup/path
            dst.parent.mkdir(parents=True,exist_ok=True)
            dst.write_bytes(data)
    build=root/".pio/build/cardputer-adv"
    if build.is_dir():
        for binary in build.glob("*.bin"):
            shutil.copyfile(binary,backup/binary.name)
    try:
        if args.lora_cap:
            git(root,"apply",str(CAP_PATCH))
        for path,data in after.items():
            (root/path).write_bytes(data)
        manifest={path:{"before":sha(data) if data is not None else None,
                        "after":sha((root/path).read_bytes())} for path,data in before.items()}
        (backup/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    except BaseException:
        for path,data in before.items():
            if data is not None:
                (root/path).write_bytes(data)
            elif (root/path).exists():
                (root/path).unlink()
        raise
    print("Experimental overlay installed; source and available binary backup:",backup)
    print("Compile before flashing. C5 firmware unchanged.")

if __name__=="__main__":
    try:
        main()
    except (OSError,ValueError,subprocess.CalledProcessError) as e:
        raise SystemExit("STOP: "+str(e))
