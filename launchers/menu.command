#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

while true; do
  cd "${REPO_ROOT}"
  clear || true
  echo "=============================================="
  echo "  Visual Art — Project Launcher"
  echo "  Root: ${REPO_ROOT}"
  echo "=============================================="
  echo "  1) Digital Bouquet  — Python (preview render)"
  echo "  2) Digital Bouquet  — C++ / OpenGL 4.1"
  echo "  3) Christmas Tree   — Python (ModernGL)"
  echo "  4) Christmas Tree   — C++ / OpenGL 4.1"
  echo "  0) Return to parent folder & exit"
  echo "=============================================="
  read -r -p "Select an option [0-4]: " choice

  case "${choice}" in
    1)
      VENV_DIR="${HOME}/.cache/uv-envs/digital-bouquet"
      [ -d "${VENV_DIR}" ] || "${REPO_ROOT}/digital-bouquet/python/setup_mac.sh"
      (cd "${REPO_ROOT}/digital-bouquet/python" && UV_PROJECT_ENVIRONMENT="${VENV_DIR}" uv run python main.py --quality preview)
      ;;
    2)
      BUILD_DIR="${HOME}/.cache/cpp-builds/digital-bouquet"
      [ -x "${BUILD_DIR}/digital_bouquet" ] || "${REPO_ROOT}/digital-bouquet/cpp-opengl/setup_mac.sh"
      (cd "${BUILD_DIR}" && ./digital_bouquet)
      ;;
    3)
      VENV_DIR="${HOME}/.cache/uv-envs/christmas-tree"
      [ -d "${VENV_DIR}" ] || "${REPO_ROOT}/christmas-tree/python/setup_mac.sh"
      (cd "${REPO_ROOT}/christmas-tree/python" && UV_PROJECT_ENVIRONMENT="${VENV_DIR}" uv run python main.py)
      ;;
    4)
      BUILD_DIR="${HOME}/.cache/cpp-builds/christmas-tree"
      [ -x "${BUILD_DIR}/christmas_tree" ] || "${REPO_ROOT}/christmas-tree/cpp-opengl/setup_mac.sh"
      (cd "${BUILD_DIR}" && ./christmas_tree)
      ;;
    0|q|Q)
      cd "${REPO_ROOT}"
      echo "Back in parent folder: $(pwd)"
      break
      ;;
    *)
      echo "Invalid choice."
      ;;
  esac
  echo ""
  read -r -p "Press Enter to return to menu..."
done
