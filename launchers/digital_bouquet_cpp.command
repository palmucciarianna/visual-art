#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJ_DIR="${REPO_ROOT}/digital-bouquet/cpp-opengl"
BUILD_DIR="${HOME}/.cache/cpp-builds/digital-bouquet"

if [ ! -x "${BUILD_DIR}/digital_bouquet" ]; then
  "${PROJ_DIR}/setup_mac.sh"
fi

cd "${BUILD_DIR}"
./digital_bouquet
cd "${REPO_ROOT}"

echo ""
echo "Returned to parent folder: ${REPO_ROOT}"
read -r -p "Press Enter to close..."
