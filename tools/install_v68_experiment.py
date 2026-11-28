#!/usr/bin/env python3
"""Experimental overlay for the existing validated v6.6 S3 checkout. No flashing."""
import argparse, hashlib, json, shutil, subprocess
from pathlib import Path
BASE = "8a91778e25b699c59f34542d8ea8d405fa7e4020"
DISPATCH = "src/Dispatchers/ActionDispatcher.cpp"
ROUTE = "src/Dispatchers/WirelessC5Route.h"
BLE = "src/Controllers/BluetoothController.cpp"
BLE_BLOB = "634fa9d66548bd7a62837eb44b602f456991eb1b"
ROUTE_SHA = "823a104b1cfad06f75469a0ce9e4b1fe284248ae482ca1b84f93b8eee5873ab4"
CAP = {
    "src/Data/I2cKnownAdresses.h": "9b2dc1f3aa4ad9f3028af8dbde188ae8fb47d181",
    "src/Services/LoRaService.cpp": "ed50e1a7b6556896316ab64cf1d566015ac23c9f",
    "src/Services/LoRaService.h": "ecc14606c9ee84197f15ca7f1f8f973bb82b25c6"
}
PATCH = Path(__file__).resolve().parents[1] / "patches/upstream-pr-200-lora-cap.patch"

def sha(b):
    return hashlib.sha256(b).hexdigest()

def blob(b):
    return hashlib.sha1(b"blob " + str(len(b)).encode() + b"\0" + b).hexdigest()

def replace(s, a, b):
    if s.count(a) != 1:
        raise ValueError("Missing or ambiguous anchor: " + a[:80])
    return s.replace(a, b, 1)

def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args])

def transform(dispatch, route, ble):
    if "ModeEnum::WIRELESS_EXPANDER" not in dispatch or "WirelessC5Route::dispatch" not in dispatch:
        raise ValueError("Install the known v6.6 mode 26 baseline first")
    dispatch = replace(dispatch, 'config.setMappings({"Wi-Fi / TCP 2323", "No wired expander"});',
                       'config.setMappings({"Wi-Fi / TCP 2323", "Wireless Expander"});')
    route = replace(route, '    if(!privateIp(target)) {view.println("Set c5 host <IPv4> first.");return true;}',
                    '''    if(key=="link") {
        view.println(WiFi.status()==WL_CONNECTED ? "Wi-Fi STA: CONNECTED" : "Wi-Fi STA: DISCONNECTED");
        view.println(std::string("C5 host: ")+target.toString().c_str());
        view.println("TCP: one-shot; use c5 ping to test reachability.");
        return true;
    }
    if(!privateIp(target)) {view.println("Set c5 host <IPv4> first.");return true;}''')
    route = replace(route, 'c5 host <private IPv4> | c5 commands', 'c5 host <private IPv4> | c5 link | c5 commands')
    ble = replace(ble, '    else if (root == "reset")    handleReset();',
                  '    else if (root == "reset")    handleReset();\n    else if (root == "ls")       helpShell.run(state.getCurrentMode(), false);')
    return {DISPATCH: dispatch.encode(), ROUTE: route.encode(), BLE: ble.encode()}

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("checkout", type=Path)
    group=ap.add_mutually_exclusive_group()
    group.add_argument("--check",action="store_true")
    group.add_argument("--restore",action="store_true")
    ap.add_argument("--lora-cap",action="store_true",help="Opt in to merged upstream PR #200 backport")
    args=ap.parse_args()
    root=args.checkout.resolve()
    backup=root.parent / (root.name + "-v68-experiment-backup")
    if git(root,"rev-parse","HEAD").decode().strip()!=BASE:
        raise ValueError("Expected the exact upstream v1.8 HEAD; do not apply to another revision")
    if args.restore:
        manifest=json.loads((backup/"manifest.json").read_text())
        for path,meta in manifest.items():
            if sha((root/path).read_bytes())!=meta["after"] or sha((backup/path).read_bytes())!=meta["before"]:
                raise ValueError("Changed file or backup: "+path)
        for path in manifest:
            shutil.copyfile(backup/path, root/path)
        print("Restored source files; rebuild before upload. Backup retained.")
        return
    if backup.exists():
        raise ValueError("Existing experiment backup: "+str(backup))
    original={path:(root/path).read_bytes() for path in (DISPATCH, ROUTE, BLE)}
    if sha(original[ROUTE])!=ROUTE_SHA:
        raise ValueError("Wireless adapter differs from validated baseline")
    if blob(original[BLE])!=BLE_BLOB:
        raise ValueError("Bluetooth controller differs from upstream baseline")
    edited=transform(*(original[path].decode() for path in (DISPATCH,ROUTE,BLE)))
    if args.lora_cap:
        for path,digest in CAP.items():
            original[path]=(root/path).read_bytes()
            if blob(original[path])!=digest:
                raise ValueError("LoRa Cap upstream preimage mismatch: "+path)
        git(root,"apply","--check",str(PATCH))
    if args.check:
        print("PASS: local overlay anchors and selected upstream preimages match. No files changed.")
        return
    backup.mkdir()
    for path,data in original.items():
        dst=backup/path
        dst.parent.mkdir(parents=True,exist_ok=True)
        dst.write_bytes(data)
    try:
        if args.lora_cap:
            git(root,"apply",str(PATCH))
        for path,data in edited.items():
            (root/path).write_bytes(data)
        manifest={path:{"before":sha(data),"after":sha((root/path).read_bytes())} for path,data in original.items()}
        (backup/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    except BaseException:
        for path,data in original.items():
            (root/path).write_bytes(data)
        raise
    print("Experimental overlay installed. Backup: "+str(backup))
    print("Build and test before upload; no C5 changes made.")

if __name__=="__main__":
    try:
        main()
    except (OSError,ValueError,subprocess.CalledProcessError) as e:
        raise SystemExit("STOP: "+str(e))
