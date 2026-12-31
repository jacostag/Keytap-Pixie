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
      printf 'Removes Keytap files installed under PREFIX.\n'
      exit 0
      ;;
    *)
      printf 'Unknown argument: %s\n' "$arg" >&2
      printf 'Usage: [DESTDIR=] [PREFIX=/usr/local] %s [--prefix=DIR] [--destdir=DIR]\n' "$0" >&2
      exit 1
      ;;
  esac
done

TARGET_PREFIX="${DESTDIR}${PREFIX}"

echo "Uninstalling Keytap from ${TARGET_PREFIX} ..."

rm -f "${TARGET_PREFIX}/bin/keytap-ui"
rm -f "${TARGET_PREFIX}/bin/keytap-daemon"
rm -f "${TARGET_PREFIX}/share/applications/org.kde.keytap.desktop"
rm -f "${TARGET_PREFIX}/lib/systemd/user/keytap-daemon.service"
for widget in org.kde.keytap.applet org.kde.keytap.strikes org.kde.keytap.character; do
  rm -rf "${TARGET_PREFIX}/share/plasma/plasmoids/${widget}"
done
rm -f "${TARGET_PREFIX}/share/icons/hicolor/scalable/apps/org.kde.keytap.svg"
rm -f "${TARGET_PREFIX}/share/icons/hicolor/256x256/apps/org.kde.keytap.png"
rm -f "${TARGET_PREFIX}/share/icons/hicolor/scalable/status/keytap-tray-"*.svg

if [ -z "${DESTDIR}" ] && command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "${TARGET_PREFIX}/share/applications" >/dev/null 2>&1 || true
fi

cat <<EOF

Keytap has been removed from ${TARGET_PREFIX}.

If you also enabled "Start on Plasma Login", remove the autostart entry if present:
  rm -f "\${XDG_CONFIG_HOME:-\$HOME/.config}/autostart/org.kde.keytap.desktop"

If you no longer need keyboard input group access for other tools:
  sudo gpasswd -d "\$USER" input
EOF
