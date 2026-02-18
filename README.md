# decklink-sdi-level

CLI tool to view and toggle SMPTE 3G-SDI output level (`A`/`B`) on Blackmagic DeckLink devices.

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
dist/decklink-sdi-level_1.0.0_amd64.deb
```

## Install

```bash
sudo dpkg -i dist/decklink-sdi-level_1.0.0_amd64.deb
```

If dependencies are missing:

```bash
sudo apt-get -f install
```

## Use

Interactive tool:

```bash
sdi-level
```

Direct helper JSON commands:

```bash
/opt/decklink-sdi-level/decklink_level list-json
/opt/decklink-sdi-level/decklink_level toggle-json 0
/opt/decklink-sdi-level/decklink_level toggle-all-json
```

## Uninstall

```bash
sudo dpkg -r decklink-sdi-level
```

## User guide

Installed with the package at:

```text
/usr/share/doc/decklink-sdi-level/USER_GUIDE.md
```
