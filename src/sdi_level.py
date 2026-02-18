#!/usr/bin/env python3
import json
import subprocess
import sys
from typing import Any, Dict, List

BIN = "/opt/decklink-sdi-level/decklink_level"

def run_json(args: List[str]) -> Dict[str, Any]:
    try:
        out = subprocess.check_output([BIN] + args, text=True, stderr=subprocess.STDOUT)
    except FileNotFoundError:
        print(f"ERROR: helper binary not found: {BIN}")
        print("Did you compile it? (see commands below)")
        sys.exit(127)
    except subprocess.CalledProcessError as e:
        # The helper prints JSON even on failure, but just in case:
        out = e.output

    out = out.strip()
    if not out:
        return {"ok": False, "error": "Empty output from helper"}

    try:
        return json.loads(out)
    except json.JSONDecodeError:
        return {"ok": False, "error": "Non-JSON output from helper", "raw": out}

def print_devices(devs: List[Dict[str, Any]]) -> None:
    for d in devs:
        idx = d.get("index")
        name = d.get("name", "(unknown)")
        supported = d.get("supported", False)
        readable = d.get("readable", False)
        level = d.get("level")

        if not supported:
            print(f"[{idx}] {name} | SMPTE Level: (no IDeckLinkConfiguration)")
        elif not readable or level is None:
            print(f"[{idx}] {name} | SMPTE Level: (unreadable/unsupported)")
        else:
            print(f"[{idx}] {name} | SMPTE Level: {level}")

def list_levels() -> List[Dict[str, Any]]:
    res = run_json(["list-json"])
    if not res.get("ok"):
        print("ERROR listing devices:", res.get("error") or res)
        if "raw" in res:
            print(res["raw"])
        sys.exit(2)
    return res.get("devices", [])

def toggle_one(index: int) -> Dict[str, Any]:
    return run_json(["toggle-json", str(index)])

def toggle_all() -> Dict[str, Any]:
    return run_json(["toggle-all-json"])

def main() -> None:
    print("\n== Current SDI output levels ==\n")
    devices = list_levels()
    print_devices(devices)

    if not devices:
        print("\nNo devices found.")
        sys.exit(0)

    max_idx = max(d.get("index", -1) for d in devices)
    print("\nChoose an index to toggle, or type 'all' to toggle all, or 'q' to quit.")
    choice = input("> ").strip().lower()

    if choice in ("q", "quit", "exit"):
        return

    if choice == "all":
        print("\n== Toggling all ==\n")
        res = toggle_all()
        if not res.get("ok"):
            print("ERROR:", res.get("error") or res)
        # Print per-device results
        for r in res.get("results", []):
            idx = r.get("index")
            name = r.get("name", "(unknown)")
            ok = r.get("ok", False)
            was = r.get("was")
            now = r.get("now")
            err = r.get("error")
            if ok:
                print(f"[{idx}] {name} | {was} -> {now} | VERIFIED")
            else:
                print(f"[{idx}] {name} | FAILED | error={err}")
        if not res.get("allOk", False):
            sys.exit(6)

    else:
        try:
            idx = int(choice)
        except ValueError:
            print("Invalid input.")
            sys.exit(2)

        if idx < 0 or idx > max_idx:
            print(f"Index out of range. Valid: 0..{max_idx}")
            sys.exit(3)

        print(f"\n== Toggling index {idx} ==\n")
        res = toggle_one(idx)
        if res.get("ok"):
            print(f"[{idx}] {res.get('name','(unknown)')} | {res.get('was')} -> {res.get('now')} | VERIFIED")
        else:
            print(f"FAILED: {res.get('error') or res}")
            sys.exit(5)

    print("\n== Verifying (re-reading levels) ==\n")
    devices2 = list_levels()
    print_devices(devices2)

if __name__ == "__main__":
    main()