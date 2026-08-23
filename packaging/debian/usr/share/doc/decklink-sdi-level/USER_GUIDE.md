# DeckLink SDI Tools - User Guide

This package installs a command-line tool for Blackmagic DeckLink devices. It can:

- View and toggle the SMPTE 3G-SDI output level (`A`/`B`)
- Select what the SDI output shows at end of stream: a black frame, or a freeze of the last frame

## What gets installed

- App files: `/opt/decklink-sdi-level`
- Helper binary: `/opt/decklink-sdi-level/decklink_level`
- Launcher command: `/usr/local/bin/sdi-tools`

## Prerequisites

- Linux `amd64`
- Blackmagic Desktop Video runtime installed (provides `libDeckLinkAPI`)
- `python3`

Note: package dependencies also include `g++`, `build-essential`, and `libc6-dev` because the helper is compiled during install.

## Install

From the directory containing your `.deb`:

```bash
sudo dpkg -i decklink-sdi-level_1.1.0_amd64.deb
```

If `dpkg` reports missing dependencies:

```bash
sudo apt-get -f install
```

After install, run:

```bash
sdi-tools
```

## Basic usage

Run the tool:

```bash
sdi-tools
```

Flow:

1. It lists detected DeckLink devices with their current SDI level and end-of-stream output.
2. Prompts for what to change: `1` for SDI level, `2` for end-of-stream output, or `q` to quit.
3. Applies the change to one device index or to `all`.
4. Verifies by reading the settings back.

Example output line:

```text
[0] DeckLink 8K Pro | SMPTE Level: A | End of stream: Black frame
```

### End-of-stream output

This controls what the card sends on SDI once playback stops - for example when a
stream ends or the feeding application closes:

- **Black frame** - the output goes to black.
- **Freeze last frame** - the output holds the final frame that was played out.

Choosing option `2` prompts for the mode, then for the device index or `all`:

```text
What should the output show at end of stream?
  1) Black frame
  2) Freeze last frame
  q) Quit
```

The setting is written to the device preferences, so it persists across reboots.

## Non-interactive helper commands

If you want JSON output for scripting, call the helper directly:

```bash
/opt/decklink-sdi-level/decklink_level list-json
/opt/decklink-sdi-level/decklink_level toggle-json 0
/opt/decklink-sdi-level/decklink_level toggle-all-json
/opt/decklink-sdi-level/decklink_level set-idle-json 0 lastframe
/opt/decklink-sdi-level/decklink_level set-idle-all-json black
```

End-of-stream modes are `black` and `lastframe`. `list-json` reports each device's
current mode in the `idle` field (`null` when the device does not expose it).

Exit codes: `0` success, `2` cannot reach the DeckLink runtime, `5` single-device
failure, `6` one or more devices failed in an `-all-` command.

## Uninstall

```bash
sudo dpkg -r decklink-sdi-level
```

This removes the launcher `/usr/local/bin/sdi-tools`.

## Troubleshooting

- `CreateDeckLinkIteratorInstance() failed`
  - Install/repair Blackmagic Desktop Video runtime and reboot if needed.
- `helper binary not found: /opt/decklink-sdi-level/decklink_level`
  - Reinstall the package; post-install compiles this binary.
- `No IDeckLinkConfiguration interface` or unreadable level
  - Device/driver path may not expose SMPTE level control for that card/output mode.
- `Cannot read bmdDeckLinkConfigVideoOutputIdleOperation`
  - That card/driver does not expose the end-of-stream output setting. The tool shows
    `End of stream: (unreadable/unsupported)` for such devices.
- Permission denied errors
  - Run with `sudo` if your environment requires elevated access to hardware.
