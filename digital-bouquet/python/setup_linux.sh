#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export UV_PROJECT_ENVIRONMENT="${XDG_CACHE_HOME:-${HOME}/.cache}/uv-envs/digital-bouquet"

if ! command -v uv >/dev/null 2>&1; then
  echo "uv not found. Installing to ~/.local/bin..."
  curl -LsSf https://astral.sh/uv/install.sh | sh
  export PATH="${HOME}/.local/bin:${PATH}"
fi

if ! command -v ffmpeg >/dev/null 2>&1; then
  echo "Note: ffmpeg not found. Install via your package manager (e.g. sudo apt install ffmpeg) for MP4 export; GIF fallback works without it."
fi

mkdir -p "${UV_PROJECT_ENVIRONMENT}"
cd "${SCRIPT_DIR}"
uv sync --extra dev

echo ""
echo "Setup complete! Run:"
echo "  UV_PROJECT_ENVIRONMENT=\"${UV_PROJECT_ENVIRONMENT}\" uv run python main.py --quality preview"
