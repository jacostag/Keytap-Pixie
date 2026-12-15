#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

VERSION="$(sed -n 's/^project(keytap VERSION \([0-9.]*\).*/\1/p' "${ROOT_DIR}/CMakeLists.txt")"
if [[ -z "${VERSION}" ]]; then
  VERSION="1.1.0"
fi

ARCH="${ARCH:-$(uname -m)}"
PKG_NAME="keytap-${VERSION}-linux-${ARCH}-bin"
DIST_DIR="${ROOT_DIR}/dist"
TARBALL_PATH="${DIST_DIR}/${PKG_NAME}.tar.gz"

WORK_DIR="$(mktemp -d)"
cleanup() {
  rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

BUILD_DIR="${WORK_DIR}/build"
STAGE_DIR="${WORK_DIR}/stage"
PKG_DIR="${WORK_DIR}/${PKG_NAME}"

echo "Building precompiled Keytap ${VERSION} (${ARCH}) binary bundle..."
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr/local \
  -DBUILD_TESTING=OFF \
  -DKEYTAP_BUILD_TESTS=OFF

cmake --build "${BUILD_DIR}" -j"$(nproc)"
DESTDIR="${STAGE_DIR}" cmake --install "${BUILD_DIR}" --strip

if command -v strip >/dev/null 2>&1; then
  strip --strip-all "${STAGE_DIR}/usr/local/bin/keytap-ui" || true
fi

echo "Assembling precompiled binary archive..."
mkdir -p "${PKG_DIR}"
cp -a "${STAGE_DIR}/usr/local/bin" "${PKG_DIR}/"
cp -a "${STAGE_DIR}/usr/local/share" "${PKG_DIR}/"

cp -a "${ROOT_DIR}/README.md" "${PKG_DIR}/"
cp -a "${ROOT_DIR}/LICENSE" "${PKG_DIR}/"
install -m 0755 "${ROOT_DIR}/packaging/tarball/install.sh" "${PKG_DIR}/install.sh"
install -m 0755 "${ROOT_DIR}/packaging/tarball/uninstall.sh" "${PKG_DIR}/uninstall.sh"

mkdir -p "${DIST_DIR}"
tar -czf "${TARBALL_PATH}" -C "${WORK_DIR}" "${PKG_NAME}"

echo "Created ${TARBALL_PATH}"
