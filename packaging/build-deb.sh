#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PKG_ROOT="${ROOT_DIR}/packaging/debian"
SRC_ROOT="${ROOT_DIR}/src"
OUT_DIR="${ROOT_DIR}/dist"

CONTROL_FILE="${PKG_ROOT}/DEBIAN/control"
PKG_NAME="$(awk -F': ' '$1=="Package"{print $2}' "${CONTROL_FILE}")"
PKG_VER="$(awk -F': ' '$1=="Version"{print $2}' "${CONTROL_FILE}")"
PKG_ARCH="$(awk -F': ' '$1=="Architecture"{print $2}' "${CONTROL_FILE}")"

STAGE_DIR="$(mktemp -d "${TMPDIR:-/tmp}/${PKG_NAME}.XXXXXX")"
trap 'rm -rf "${STAGE_DIR}"' EXIT

mkdir -p \
  "${STAGE_DIR}/DEBIAN" \
  "${STAGE_DIR}/opt/decklink-sdi-level/headers" \
  "${STAGE_DIR}/usr/share/doc/decklink-sdi-level" \
  "${OUT_DIR}"

cp "${PKG_ROOT}/DEBIAN/control" "${STAGE_DIR}/DEBIAN/control"
cp "${PKG_ROOT}/DEBIAN/postinst" "${STAGE_DIR}/DEBIAN/postinst"
cp "${PKG_ROOT}/DEBIAN/prerm" "${STAGE_DIR}/DEBIAN/prerm"

chmod 0644 "${STAGE_DIR}/DEBIAN/control"
chmod 0755 "${STAGE_DIR}/DEBIAN/postinst" "${STAGE_DIR}/DEBIAN/prerm"

cp "${SRC_ROOT}/sdi_level.py" "${STAGE_DIR}/opt/decklink-sdi-level/sdi_level.py"
cp "${SRC_ROOT}/decklink_level.cpp" "${STAGE_DIR}/opt/decklink-sdi-level/decklink_level.cpp"
cp "${SRC_ROOT}/headers/"*.h "${STAGE_DIR}/opt/decklink-sdi-level/headers/"
cp "${PKG_ROOT}/usr/share/doc/decklink-sdi-level/USER_GUIDE.md" \
  "${STAGE_DIR}/usr/share/doc/decklink-sdi-level/USER_GUIDE.md"

chmod 0644 \
  "${STAGE_DIR}/opt/decklink-sdi-level/sdi_level.py" \
  "${STAGE_DIR}/opt/decklink-sdi-level/decklink_level.cpp" \
  "${STAGE_DIR}/opt/decklink-sdi-level/headers/"*.h \
  "${STAGE_DIR}/usr/share/doc/decklink-sdi-level/USER_GUIDE.md"

OUT_FILE="${OUT_DIR}/${PKG_NAME}_${PKG_VER}_${PKG_ARCH}.deb"
dpkg-deb --build "${STAGE_DIR}" "${OUT_FILE}"

echo "Built: ${OUT_FILE}"
