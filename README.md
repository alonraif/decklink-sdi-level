# decklink-sdi-level

CLI tool for Blackmagic DeckLink devices. Views and toggles SMPTE 3G-SDI output level
(`A`/`B`), and selects what the SDI output shows at end of stream (black frame or
freeze last frame).

## Repository layout

- `src/`: Python CLI, C++ helper source, DeckLink headers
- `packaging/debian/`: Debian package metadata and packaged docs
- `packaging/build-deb.sh`: Build script for `.deb`
- `dist/`: Build output directory (gitignored)

## Prerequisites

- Linux `amd64`
- Blackmagic Desktop Video runtime (provides `libDeckLinkAPI`)
- `python3`
- `g++`, `build-essential`, `libc6-dev`
- `dpkg-deb` (to build package)

## Build the Debian package

```bash
./packaging/build-deb.sh
```

Expected output file:

```text
dist/decklink-sdi-level_1.1.0_amd64.deb
```

## Install

```bash
sudo dpkg -i dist/decklink-sdi-level_1.1.0_amd64.deb
```

If dependencies are missing:

```bash
sudo apt-get -f install
```

## Use

Interactive tool:

```bash
sdi-tools
```

Direct helper JSON commands:

```bash
/opt/decklink-sdi-level/decklink_level list-json
/opt/decklink-sdi-level/decklink_level toggle-json 0
/opt/decklink-sdi-level/decklink_level toggle-all-json
/opt/decklink-sdi-level/decklink_level set-idle-json 0 lastframe
/opt/decklink-sdi-level/decklink_level set-idle-all-json black
```

End-of-stream modes are `black` (output a black frame) and `lastframe` (hold the
last frame that was played out).

## Uninstall

```bash
sudo dpkg -r decklink-sdi-level
```

## User guide

Installed with the package at:

```text
/usr/share/doc/decklink-sdi-level/USER_GUIDE.md
```
