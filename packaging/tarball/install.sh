#!/bin/sh
set -eu

PREFIX="${PREFIX:-/usr/local}"

for arg in "$@"; do
  case "$arg" in
    --prefix=*)
      PREFIX="${arg#--prefix=}"
      ;;
    -h|--help)
      printf 'Usage: [PREFIX=/usr/local] %s [--prefix=DIR]\n' "$0"
      printf 'Installs Keytap binaries, desktop entry, Plasma applet, and systemd user service.\n'
      exit 0
      ;;
    *)
      printf 'Unknown argument: %s\n' "$arg" >&2
      printf 'Usage: [PREFIX=/usr/local] %s [--prefix=DIR]\n' "$0" >&2
      exit 1
      ;;
  esac
done

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

echo "Installing Keytap to ${PREFIX} ..."

install -d "${PREFIX}/bin"
install -m 0755 "${SCRIPT_DIR}/bin/keytap-daemon" "${PREFIX}/bin/keytap-daemon"
install -m 0755 "${SCRIPT_DIR}/bin/keytap-ui" "${PREFIX}/bin/keytap-ui"

install -d "${PREFIX}/share/applications"
install -m 0755 "${SCRIPT_DIR}/share/applications/org.kde.keytap.desktop" \
  "${PREFIX}/share/applications/org.kde.keytap.desktop"

if [ -d "${SCRIPT_DIR}/share/plasma/plasmoids/org.kde.keytap.applet" ]; then
  install -d "${PREFIX}/share/plasma/plasmoids"
  rm -rf "${PREFIX}/share/plasma/plasmoids/org.kde.keytap.applet"
  cp -a "${SCRIPT_DIR}/share/plasma/plasmoids/org.kde.keytap.applet" \
    "${PREFIX}/share/plasma/plasmoids/"
fi

if [ -d "${SCRIPT_DIR}/share/icons" ]; then
  install -d "${PREFIX}/share/icons"
  cp -a "${SCRIPT_DIR}/share/icons/." "${PREFIX}/share/icons/"
fi

install -d "${PREFIX}/lib/systemd/user"
sed "s|^ExecStart=.*|ExecStart=${PREFIX}/bin/keytap-daemon|" \
  "${SCRIPT_DIR}/lib/systemd/user/keytap-daemon.service" \
  > "${PREFIX}/lib/systemd/user/keytap-daemon.service"
chmod 0644 "${PREFIX}/lib/systemd/user/keytap-daemon.service"

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "${PREFIX}/share/applications" >/dev/null 2>&1 || true
fi

cat <<EOF

Keytap has been installed to ${PREFIX}.

Next steps to enable the background keystroke counter on Wayland:
  1. Grant read-only keyboard pulse access (log out and back in once):
       sudo usermod -aG input "\$USER"

  2. Enable and start the systemd user daemon:
       systemctl --user daemon-reload
       systemctl --user reenable ${PREFIX}/lib/systemd/user/keytap-daemon.service
       systemctl --user restart keytap-daemon

  3. Launch Keytap:
       ${PREFIX}/bin/keytap-ui &
EOF
