# DeckLink SDI Level Tool - User Guide

This package installs a command-line tool to view and toggle SMPTE 3G-SDI output level (`A`/`B`) on Blackmagic DeckLink devices.

## What gets installed

- App files: `/opt/decklink-sdi-level`
- Helper binary: `/opt/decklink-sdi-level/decklink_level`
- Launcher command: `/usr/local/bin/sdi-level`

## Prerequisites

- Linux `amd64`
- Blackmagic Desktop Video runtime installed (provides `libDeckLinkAPI`)
- `python3`

Note: package dependencies also include `g++`, `build-essential`, and `libc6-dev` because the helper is compiled during install.

## Install

From the directory containing your `.deb`:

```bash
sudo dpkg -i decklink-sdi-level_1.0.0_amd64.deb
```

If `dpkg` reports missing dependencies:

```bash
sudo apt-get -f install
```

After install, run:

```bash
sdi-level
```

## Basic usage

Run the tool:

```bash
sdi-level
```

Flow:

1. It lists detected DeckLink devices and their current SDI level.
2. Prompts for one device index, `all`, or `q`.
3. Toggles level `A <-> B`.
4. Verifies by reading back levels.

Example output line:

```text
[0] DeckLink 8K Pro | SMPTE Level: A
```

## Non-interactive helper commands

If you want JSON output for scripting, call the helper directly:

```bash
/opt/decklink-sdi-level/decklink_level list-json
/opt/decklink-sdi-level/decklink_level toggle-json 0
/opt/decklink-sdi-level/decklink_level toggle-all-json
```

## Uninstall

```bash
sudo dpkg -r decklink-sdi-level
```

This removes the launcher `/usr/local/bin/sdi-level`.

## Troubleshooting

- `CreateDeckLinkIteratorInstance() failed`
  - Install/repair Blackmagic Desktop Video runtime and reboot if needed.
- `helper binary not found: /opt/decklink-sdi-level/decklink_level`
  - Reinstall the package; post-install compiles this binary.
- `No IDeckLinkConfiguration interface` or unreadable level
  - Device/driver path may not expose SMPTE level control for that card/output mode.
- Permission denied errors
  - Run with `sudo` if your environment requires elevated access to hardware.
