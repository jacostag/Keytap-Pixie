#!/usr/bin/env bash
set -euo pipefail

MODE="universal"
for arg in "$@"; do
  case "${arg}" in
    --both)
      MODE="both"
      ;;
    --bin-only)
      MODE="bin"
      ;;
    --universal-only)
      MODE="universal"
      ;;
    -h|--help)
      echo "Usage: $0 [--universal-only | --bin-only | --both]"
      exit 0
      ;;
    *)
      echo "Unknown argument: ${arg}" >&2
      echo "Usage: $0 [--universal-only | --bin-only | --both]" >&2
      exit 1
      ;;
  esac
done

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

VERSION="$(sed -n 's/^project(keytap VERSION \([0-9.]*\).*/\1/p' "${ROOT_DIR}/CMakeLists.txt")"
if [[ -z "${VERSION}" ]]; then
  echo "Error: Could not read project version from CMakeLists.txt" >&2
  exit 1
fi

ARCH="${ARCH:-$(uname -m)}"
DIST_DIR="${ROOT_DIR}/dist"

WORK_DIR="$(mktemp -d)"
cleanup() {
  rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

BUILD_DIR="${WORK_DIR}/build"
STAGE_DIR="${WORK_DIR}/stage"

CMAKE_ARGS=(
  -S "${ROOT_DIR}"
  -B "${BUILD_DIR}"
  -DCMAKE_BUILD_TYPE=Release
  -DCMAKE_INSTALL_PREFIX=/usr/local
  -DBUILD_TESTING=OFF
  -DKEYTAP_BUILD_TESTS=OFF
)
if command -v ninja >/dev/null 2>&1; then
  CMAKE_ARGS+=(-G Ninja)
fi
if [[ -n "${CMAKE_CXX_COMPILER_LAUNCHER:-}" ]]; then
  CMAKE_ARGS+=("-DCMAKE_CXX_COMPILER_LAUNCHER=${CMAKE_CXX_COMPILER_LAUNCHER}")
fi

echo "Building Keytap ${VERSION} (${ARCH})..."
cmake "${CMAKE_ARGS[@]}"
cmake --build "${BUILD_DIR}" -j"$(nproc)"
DESTDIR="${STAGE_DIR}" cmake --install "${BUILD_DIR}" --strip

if command -v strip >/dev/null 2>&1; then
  strip --strip-all "${STAGE_DIR}/usr/local/bin/keytap-ui" || true
fi

package_variant() {
  local suffix="$1"
  local pkg_name="keytap-${VERSION}-linux-${ARCH}${suffix}"
  local pkg_dir="${WORK_DIR}/${pkg_name}"
  local tarball_path="${DIST_DIR}/${pkg_name}.tar.gz"

  echo "Assembling ${pkg_name}.tar.gz..."
  rm -rf "${pkg_dir}"
  mkdir -p "${pkg_dir}"
  cp -a "${STAGE_DIR}/usr/local/bin" "${pkg_dir}/"
  cp -a "${STAGE_DIR}/usr/local/share" "${pkg_dir}/"
  cp -a "${ROOT_DIR}/README.md" "${pkg_dir}/"
  cp -a "${ROOT_DIR}/LICENSE" "${pkg_dir}/"
  install -m 0755 "${ROOT_DIR}/packaging/tarball/install.sh" "${pkg_dir}/install.sh"
  install -m 0755 "${ROOT_DIR}/packaging/tarball/uninstall.sh" "${pkg_dir}/uninstall.sh"

  mkdir -p "${DIST_DIR}"
  tar -czf "${tarball_path}" -C "${WORK_DIR}" "${pkg_name}"
  echo "Created ${tarball_path}"
}

case "${MODE}" in
  universal)
    package_variant ""
    ;;
  bin)
    package_variant "-bin"
    ;;
  both)
    package_variant ""
    package_variant "-bin"
    ;;
esac
