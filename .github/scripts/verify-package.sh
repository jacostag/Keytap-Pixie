#!/usr/bin/env bash
set -euo pipefail

usage() {
  echo "Usage: $0 (--staged DIR | --tarball FILE | --arch FILE | --rpm FILE | --deb FILE)" >&2
  exit 1
}

if [ $# -ne 2 ]; then
  usage
fi

MODE="$1"
TARGET="$2"

TMPD=""
cleanup() {
  if [ -n "${TMPD}" ] && [ -d "${TMPD}" ]; then
    rm -rf "${TMPD}"
  fi
}
trap cleanup EXIT

ROOT=""
case "${MODE}" in
  --staged)
    test -d "${TARGET}"
    ROOT="${TARGET}"
    ;;
  --tarball)
    test -f "${TARGET}"
    TMPD="$(mktemp -d)"
    tar -xzf "${TARGET}" -C "${TMPD}"
    ROOT="$(find "${TMPD}" -mindepth 1 -maxdepth 1 -type d | head -n 1)"
    ;;
  --arch)
    test -f "${TARGET}"
    TMPD="$(mktemp -d)"
    tar --zstd -xf "${TARGET}" -C "${TMPD}"
    ROOT="${TMPD}/usr"
    ;;
  --rpm)
    test -f "${TARGET}"
    TMPD="$(mktemp -d)"
    ABS_TARGET="$(cd "$(dirname "${TARGET}")" && pwd)/$(basename "${TARGET}")"
    (cd "${TMPD}" && rpm2cpio "${ABS_TARGET}" | cpio -idmu --quiet)
    ROOT="${TMPD}/usr"
    ;;
  --deb)
    test -f "${TARGET}"
    TMPD="$(mktemp -d)"
    dpkg-deb -x "${TARGET}" "${TMPD}"
    ROOT="${TMPD}/usr"
    ;;
  *)
    usage
    ;;
esac

if [ -z "${ROOT}" ] || [ ! -d "${ROOT}" ]; then
  echo "Failed to locate package root for ${TARGET}" >&2
  exit 1
fi

BIN="${ROOT}/bin/keytap-ui"
if [ ! -x "${BIN}" ]; then
  echo "Missing executable binary: ${BIN}" >&2
  exit 1
fi

FILE_INFO="$(file "${BIN}")"
grep -q "stripped" <<< "${FILE_INFO}"
if grep -q "not stripped" <<< "${FILE_INFO}"; then
  echo "Binary is not stripped: ${FILE_INFO}" >&2
  exit 1
fi
if readelf -S "${BIN}" | grep -E '\.debug_|\.symtab' >/dev/null; then
  echo "Binary contains debug sections or symtab" >&2
  exit 1
fi
if strings "${BIN}" | grep -F -- "--smoke-test" >/dev/null; then
  echo "Binary contains test-only --smoke-test string" >&2
  exit 1
fi

REQUIRED_FILES=(
  "share/applications/org.kde.keytap.desktop"
  "share/icons/hicolor/scalable/apps/org.kde.keytap.svg"
  "share/icons/hicolor/256x256/apps/org.kde.keytap.png"
  "share/plasma/plasmoids/org.kde.keytap.applet/metadata.json"
  "share/plasma/plasmoids/org.kde.keytap.applet/contents/ui/main.qml"
  "share/plasma/plasmoids/org.kde.keytap.strikes/metadata.json"
  "share/plasma/plasmoids/org.kde.keytap.strikes/contents/ui/main.qml"
  "share/plasma/plasmoids/org.kde.keytap.character/metadata.json"
  "share/plasma/plasmoids/org.kde.keytap.character/contents/ui/main.qml"
)

for rel in "${REQUIRED_FILES[@]}"; do
  if [ ! -f "${ROOT}/${rel}" ]; then
    echo "Missing required packaged file: ${rel}" >&2
    exit 1
  fi
done

SIZE="$(du -h "${BIN}" | cut -f1)"
BYTES="$(stat -c%s "${BIN}")"
echo "Verified ${TARGET}: stripped keytap-ui (${SIZE}, ${BYTES} bytes) + desktop, icons, and 3 plasmoids."
