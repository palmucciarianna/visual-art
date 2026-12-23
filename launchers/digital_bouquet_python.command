#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJ_DIR="${REPO_ROOT}/digital-bouquet/python"
VENV_DIR="${HOME}/.cache/uv-envs/digital-bouquet"

if [ ! -d "${VENV_DIR}" ]; then
  "${PROJ_DIR}/setup_mac.sh"
fi

cd "${PROJ_DIR}"
UV_PROJECT_ENVIRONMENT="${VENV_DIR}" uv run python main.py --quality preview
cd "${REPO_ROOT}"

echo ""
echo "Returned to parent folder: ${REPO_ROOT}"
read -r -p "Press Enter to close..."
