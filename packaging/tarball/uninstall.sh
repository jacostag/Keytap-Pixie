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
      printf 'Removes Keytap files installed under PREFIX.\n'
      exit 0
      ;;
    *)
      printf 'Unknown argument: %s\n' "$arg" >&2
      printf 'Usage: [PREFIX=/usr/local] %s [--prefix=DIR]\n' "$0" >&2
      exit 1
      ;;
  esac
done

echo "Uninstalling Keytap from ${PREFIX} ..."

rm -f "${PREFIX}/bin/keytap-daemon"
rm -f "${PREFIX}/bin/keytap-ui"
rm -f "${PREFIX}/share/applications/org.kde.keytap.desktop"
rm -f "${PREFIX}/lib/systemd/user/keytap-daemon.service"
rm -rf "${PREFIX}/share/plasma/plasmoids/org.kde.keytap.applet"

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "${PREFIX}/share/applications" >/dev/null 2>&1 || true
fi

cat <<EOF

Keytap has been removed from ${PREFIX}.

To stop and disable the background user service (run as your normal user):
  systemctl --user disable --now keytap-daemon.service
  systemctl --user daemon-reload

If you no longer need keyboard input group access for other tools:
  sudo gpasswd -d "\$USER" input
EOF
