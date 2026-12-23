#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export UV_PROJECT_ENVIRONMENT="${HOME}/.cache/uv-envs/digital-bouquet"

export PATH="${HOME}/.local/bin:/opt/homebrew/bin:${PATH}"

if ! command -v uv >/dev/null 2>&1; then
  echo "uv not found. Installing..."
  if command -v brew >/dev/null 2>&1 && brew install uv; then
    true
  else
    curl -LsSf https://astral.sh/uv/install.sh | sh
    export PATH="${HOME}/.local/bin:${PATH}"
  fi
fi

if ! command -v ffmpeg >/dev/null 2>&1; then
  echo "Note: ffmpeg not found. MP4 export requires ffmpeg (brew install ffmpeg); GIF fallback remains available."
fi

mkdir -p "${UV_PROJECT_ENVIRONMENT}"
cd "${SCRIPT_DIR}"
uv sync --extra dev

echo ""
echo "Setup complete! Run:"
echo "  UV_PROJECT_ENVIRONMENT=\"${UV_PROJECT_ENVIRONMENT}\" uv run python main.py --quality preview"
