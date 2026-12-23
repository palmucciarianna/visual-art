#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJ_DIR="${REPO_ROOT}/christmas-tree/cpp-opengl"
BUILD_DIR="${HOME}/.cache/cpp-builds/christmas-tree"

if [ ! -x "${BUILD_DIR}/christmas_tree" ]; then
  "${PROJ_DIR}/setup_mac.sh"
fi

cd "${BUILD_DIR}"
./christmas_tree
cd "${REPO_ROOT}"

echo ""
echo "Returned to parent folder: ${REPO_ROOT}"
read -r -p "Press Enter to close..."
