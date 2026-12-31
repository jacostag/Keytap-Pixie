#!/bin/sh
set -eu

PREFIX="${PREFIX:-/usr/local}"
DESTDIR="${DESTDIR:-}"

for arg in "$@"; do
  case "$arg" in
    --prefix=*)
      PREFIX="${arg#--prefix=}"
      ;;
    --destdir=*)
      DESTDIR="${arg#--destdir=}"
      ;;
    -h|--help)
      printf 'Usage: [DESTDIR=] [PREFIX=/usr/local] %s [--prefix=DIR] [--destdir=DIR]\n' "$0"
      printf 'Installs Keytap binary, desktop entry, icons, and Plasma widgets.\n'
      exit 0
      ;;
    *)
      printf 'Unknown argument: %s\n' "$arg" >&2
      printf 'Usage: [DESTDIR=] [PREFIX=/usr/local] %s [--prefix=DIR] [--destdir=DIR]\n' "$0" >&2
      exit 1
      ;;
  esac
done

SCRIPT_DIR=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
TARGET_PREFIX="${DESTDIR}${PREFIX}"

echo "Installing Keytap to ${TARGET_PREFIX} ..."

install -d "${TARGET_PREFIX}/bin"
install -m 0755 "${SCRIPT_DIR}/bin/keytap-ui" "${TARGET_PREFIX}/bin/keytap-ui"

install -d "${TARGET_PREFIX}/share/applications"
install -m 0755 "${SCRIPT_DIR}/share/applications/org.kde.keytap.desktop" \
  "${TARGET_PREFIX}/share/applications/org.kde.keytap.desktop"

for widget in org.kde.keytap.applet org.kde.keytap.strikes org.kde.keytap.character; do
  if [ -d "${SCRIPT_DIR}/share/plasma/plasmoids/${widget}" ]; then
    install -d "${TARGET_PREFIX}/share/plasma/plasmoids"
    rm -rf "${TARGET_PREFIX}/share/plasma/plasmoids/${widget}"
    cp -a "${SCRIPT_DIR}/share/plasma/plasmoids/${widget}" \
      "${TARGET_PREFIX}/share/plasma/plasmoids/"
  fi
done

if [ -d "${SCRIPT_DIR}/share/icons" ]; then
  install -d "${TARGET_PREFIX}/share/icons"
  cp -a "${SCRIPT_DIR}/share/icons/." "${TARGET_PREFIX}/share/icons/"
fi

if [ -z "${DESTDIR}" ] && command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "${TARGET_PREFIX}/share/applications" >/dev/null 2>&1 || true
fi

cat <<EOF

Keytap has been installed to ${TARGET_PREFIX}.

Next steps to enable keystroke tracking on Wayland:
  1. Grant read-only keyboard pulse access (log out and back in once):
       sudo usermod -aG input "\$USER"

  2. Launch Keytap:
       ${PREFIX}/bin/keytap-ui &

  Tip: enable "Start on Plasma Login" in Companion Settings for automatic startup — no systemd service needed!
EOF
