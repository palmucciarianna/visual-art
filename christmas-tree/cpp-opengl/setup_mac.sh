#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${HOME}/.cache/cpp-builds/christmas-tree"
DEPS_DIR="${HOME}/.cache/cpp-deps"

for tool in cmake git; do
  if ! command -v "${tool}" >/dev/null 2>&1; then
    echo "Error: ${tool} is required."
    exit 1
  fi
done

mkdir -p "${BUILD_DIR}" "${DEPS_DIR}"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_BASE_DIR="${DEPS_DIR}"

cmake --build "${BUILD_DIR}" --parallel "$(sysctl -n hw.ncpu)"

echo ""
echo "Build complete! Run from external build directory:"
echo "  cd \"${BUILD_DIR}\" && ./christmas_tree"
