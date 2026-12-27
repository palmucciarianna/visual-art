#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export UV_PROJECT_ENVIRONMENT="${HOME}/.cache/uv-envs/botanical-bouquet"
export PATH="${HOME}/.local/bin:/opt/homebrew/bin:${PATH}"
if ! command -v uv >/dev/null 2>&1; then
  (command -v brew >/dev/null 2>&1 && brew install uv) || curl -LsSf https://astral.sh/uv/install.sh | sh
fi
mkdir -p "${UV_PROJECT_ENVIRONMENT}"
cd "${SCRIPT_DIR}"
uv sync --python 3.13 --extra dev
