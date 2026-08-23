#!/usr/bin/env python3
import json
import subprocess
import sys
from typing import Any, Dict, List, Optional, Union

BIN = "/opt/decklink-sdi-level/decklink_level"

# End-of-stream (idle) output modes, as reported/accepted by the helper.
IDLE_MODES = ["black", "lastframe"]
IDLE_LABELS = {
    "black": "Black frame",
    "lastframe": "Freeze last frame",
}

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

def idle_label(mode: Optional[str]) -> str:
    if mode is None:
        return "(unreadable/unsupported)"
    return IDLE_LABELS.get(mode, f"(unknown: {mode})")

def print_devices(devs: List[Dict[str, Any]]) -> None:
    for d in devs:
        idx = d.get("index")
        name = d.get("name", "(unknown)")
        supported = d.get("supported", False)
        readable = d.get("readable", False)
        level = d.get("level")

        if not supported:
            level_txt = "(no IDeckLinkConfiguration)"
        elif not readable or level is None:
            level_txt = "(unreadable/unsupported)"
        else:
            level_txt = level

        idle_txt = idle_label(d.get("idle")) if supported else "(no IDeckLinkConfiguration)"

        print(f"[{idx}] {name} | SMPTE Level: {level_txt} | End of stream: {idle_txt}")

def list_devices() -> List[Dict[str, Any]]:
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

def set_idle_one(index: int, mode: str) -> Dict[str, Any]:
    return run_json(["set-idle-json", str(index), mode])

def set_idle_all(mode: str) -> Dict[str, Any]:
    return run_json(["set-idle-all-json", mode])

def prompt_target(devices: List[Dict[str, Any]]) -> Union[str, int]:
    """Ask which device to act on. Returns 'all' or a validated index."""
    max_idx = max(d.get("index", -1) for d in devices)
    print("\nChoose an index, or type 'all' for every device, or 'q' to quit.")
    choice = input("> ").strip().lower()

    if choice in ("q", "quit", "exit"):
        sys.exit(0)

    if choice == "all":
        return "all"

    try:
        idx = int(choice)
    except ValueError:
        print("Invalid input.")
        sys.exit(2)

    if idx < 0 or idx > max_idx:
        print(f"Index out of range. Valid: 0..{max_idx}")
        sys.exit(3)

    return idx

def report_multi(res: Dict[str, Any], fmt) -> None:
    if not res.get("ok"):
        print("ERROR:", res.get("error") or res)
    for r in res.get("results", []):
        idx = r.get("index")
        name = r.get("name", "(unknown)")
        if r.get("ok", False):
            print(f"[{idx}] {name} | {fmt(r.get('was'))} -> {fmt(r.get('now'))} | VERIFIED")
        else:
            print(f"[{idx}] {name} | FAILED | error={r.get('error')}")
    if not res.get("allOk", False):
        sys.exit(6)

def action_level(devices: List[Dict[str, Any]]) -> None:
    target = prompt_target(devices)

    if target == "all":
        print("\n== Toggling SMPTE level on all devices ==\n")
        report_multi(toggle_all(), lambda v: v)
        return

    print(f"\n== Toggling SMPTE level on index {target} ==\n")
    res = toggle_one(int(target))
    if res.get("ok"):
        print(f"[{target}] {res.get('name','(unknown)')} | {res.get('was')} -> {res.get('now')} | VERIFIED")
    else:
        print(f"FAILED: {res.get('error') or res}")
        sys.exit(5)

def prompt_idle_mode() -> str:
    print("\nWhat should the output show at end of stream?")
    for i, mode in enumerate(IDLE_MODES, start=1):
        print(f"  {i}) {IDLE_LABELS[mode]}")
    print("  q) Quit")
    choice = input("> ").strip().lower()

    if choice in ("q", "quit", "exit"):
        sys.exit(0)

    # Accept either the menu number or the mode name.
    if choice in IDLE_MODES:
        return choice
    try:
        pick = int(choice)
    except ValueError:
        print("Invalid input.")
        sys.exit(2)
    if pick < 1 or pick > len(IDLE_MODES):
        print(f"Invalid input. Valid: 1..{len(IDLE_MODES)}")
        sys.exit(2)
    return IDLE_MODES[pick - 1]

def action_idle(devices: List[Dict[str, Any]]) -> None:
    mode = prompt_idle_mode()
    target = prompt_target(devices)

    if target == "all":
        print(f"\n== Setting end-of-stream output to '{IDLE_LABELS[mode]}' on all devices ==\n")
        report_multi(set_idle_all(mode), idle_label)
        return

    print(f"\n== Setting end-of-stream output to '{IDLE_LABELS[mode]}' on index {target} ==\n")
    res = set_idle_one(int(target), mode)
    if res.get("ok"):
        print(
            f"[{target}] {res.get('name','(unknown)')} | "
            f"{idle_label(res.get('was'))} -> {idle_label(res.get('now'))} | VERIFIED"
        )
    else:
        print(f"FAILED: {res.get('error') or res}")
        sys.exit(5)

def main() -> None:
    print("\n== Current DeckLink output settings ==\n")
    devices = list_devices()
    print_devices(devices)

    if not devices:
        print("\nNo devices found.")
        sys.exit(0)

    print("\nWhat do you want to change?")
    print("  1) SMPTE 3G-SDI level (toggle A <-> B)")
    print("  2) End-of-stream output (black frame / freeze last frame)")
    print("  q) Quit")
    choice = input("> ").strip().lower()

    if choice in ("q", "quit", "exit"):
        return

    if choice == "1":
        action_level(devices)
    elif choice == "2":
        action_idle(devices)
    else:
        print("Invalid input.")
        sys.exit(2)

    print("\n== Verifying (re-reading settings) ==\n")
    print_devices(list_devices())

if __name__ == "__main__":
    main()
