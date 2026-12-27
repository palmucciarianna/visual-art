#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
SRC="${SCRIPT_DIR}/VisualArtStudio.swift"
BIN_DIR="${HOME}/.cache/cpp-builds"
BIN="${BIN_DIR}/VisualArtStudio"

if ! command -v swiftc >/dev/null 2>&1; then
  exec "${SCRIPT_DIR}/menu.command"
fi

mkdir -p "${BIN_DIR}"
if [ ! -x "${BIN}" ] || [ "${SRC}" -nt "${BIN}" ]; then
  swiftc -module-cache-path /tmp/swift-module-cache -parse-as-library -O "${SRC}" -o "${BIN}"
fi

VISUAL_ART_ROOT="${REPO_ROOT}" nohup "${BIN}" >/dev/null 2>&1 &
