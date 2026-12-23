#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CACHE_ROOT="${XDG_CACHE_HOME:-${HOME}/.cache}"
BUILD_DIR="${CACHE_ROOT}/cpp-builds/digital-bouquet"
DEPS_DIR="${CACHE_ROOT}/cpp-deps"

for tool in cmake git g++; do
  if ! command -v "${tool}" >/dev/null 2>&1; then
    echo "Error: ${tool} is required."
    exit 1
  fi
done

mkdir -p "${BUILD_DIR}" "${DEPS_DIR}"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_BASE_DIR="${DEPS_DIR}"

cmake --build "${BUILD_DIR}" --parallel "$(nproc)"

echo ""
echo "Build complete! Run from external build directory:"
echo "  cd \"${BUILD_DIR}\" && ./digital_bouquet"
