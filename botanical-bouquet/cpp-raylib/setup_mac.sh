#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${HOME}/.cache/cpp-builds/botanical-bouquet"
DEPS_DIR="${HOME}/.cache/cpp-deps"
mkdir -p "${BUILD_DIR}" "${DEPS_DIR}"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_BASE_DIR="${DEPS_DIR}"
cmake --build "${BUILD_DIR}" --parallel "$(sysctl -n hw.ncpu)"
