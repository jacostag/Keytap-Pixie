#!/usr/bin/env bash
set -euo pipefail

if [ $# -ne 1 ] || ! [[ "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
  echo "Usage: $0 <major.minor.patch>" >&2
  exit 1
fi

VER="$1"
sed -i "s/^project(keytap VERSION [0-9.]*/project(keytap VERSION ${VER}/" CMakeLists.txt
sed -i "s/^pkgver=.*/pkgver=${VER}/" packaging/arch/PKGBUILD packaging/arch-bin/PKGBUILD
sed -i "s/^Version:[[:space:]]*.*/Version:        ${VER}/" packaging/fedora/keytap.spec
sed -i "s/\"Version\": \"[0-9.]*\"/\"Version\": \"${VER}\"/" plasmoid/metadata.json plasmoids/*/metadata.json

echo "Bumped version files to ${VER}."
echo "Remember to add a ## [v${VER}] section in CHANGELOG.md and entries in packaging/debian/changelog and packaging/fedora/keytap.spec."
