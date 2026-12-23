#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export UV_PROJECT_ENVIRONMENT="${XDG_CACHE_HOME:-${HOME}/.cache}/uv-envs/christmas-tree"

if ! command -v uv >/dev/null 2>&1; then
  curl -LsSf https://astral.sh/uv/install.sh | sh
  export PATH="${HOME}/.local/bin:${PATH}"
fi

mkdir -p "${UV_PROJECT_ENVIRONMENT}"
cd "${SCRIPT_DIR}"
uv sync --extra dev

echo ""
echo "Setup complete! Run:"
echo "  UV_PROJECT_ENVIRONMENT=\"${UV_PROJECT_ENVIRONMENT}\" uv run python main.py"
