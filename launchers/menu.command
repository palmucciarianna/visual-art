#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

# ANSI Colors
RST=$'\033[0m'
BOLD=$'\033[1m'
DIM=$'\033[2m'
PINK=$'\033[38;5;212m'
ROSE=$'\033[38;5;205m'
TEAL=$'\033[38;5;44m'
MINT=$'\033[38;5;121m'
GOLD=$'\033[38;5;221m'
GRAY=$'\033[38;5;244m'
WHITE=$'\033[38;5;255m'
BG_SEL=$'\033[48;5;236m'

cleanup() {
  tput cnorm 2>/dev/null || true
}
trap cleanup EXIT

status_badge() {
  local kind="$1"
  if [ "${kind}" = "bouquet_py" ]; then
    [ -d "${HOME}/.cache/uv-envs/digital-bouquet" ] && echo "${MINT}● ready${RST}" || echo "${GOLD}○ setup${RST}"
  elif [ "${kind}" = "bouquet_cpp" ]; then
    [ -x "${HOME}/.cache/cpp-builds/digital-bouquet/digital_bouquet" ] && echo "${MINT}● built${RST}" || echo "${GOLD}○ build${RST}"
  elif [ "${kind}" = "tree_py" ]; then
    [ -d "${HOME}/.cache/uv-envs/christmas-tree" ] && echo "${MINT}● ready${RST}" || echo "${GOLD}○ setup${RST}"
  elif [ "${kind}" = "tree_cpp" ]; then
    [ -x "${HOME}/.cache/cpp-builds/christmas-tree/christmas_tree" ] && echo "${MINT}● built${RST}" || echo "${GOLD}○ build${RST}"
  else
    echo "${GRAY}  exit ${RST}"
  fi
}

ITEMS=(
  "🌸🐍  Digital Bouquet   │ Python (Procedural Voxel)   "
  "🌸⚡  Digital Bouquet   │ C++17 / OpenGL 4.1          "
  "🎄🐍  Christmas Tree    │ Python (ModernGL + GLSL)    "
  "🎄⚡  Christmas Tree    │ C++17 / OpenGL 4.1          "
  "📂    Return to Parent  │ visual-art/ & Exit          "
)
KINDS=("bouquet_py" "bouquet_cpp" "tree_py" "tree_cpp" "exit")

selected=0

draw_menu() {
  clear || printf '\033[2J\033[H'
  echo ""
  echo "  ${PINK}╭──────────────────────────────────────────────────────────────╮${RST}"
  echo "  ${PINK}│${RST}  ${BOLD}${WHITE}✨ VISUAL ART STUDIO${RST}  ${DIM}${GRAY}Procedural 3D & OpenGL 4.1${RST}            ${PINK}│${RST}"
  echo "  ${PINK}│${RST}  ${DIM}${TEAL}📁 ${REPO_ROOT}${RST}"
  echo "  ${PINK}╰──────────────────────────────────────────────────────────────╯${RST}"
  echo ""
  echo "  ${TEAL}╭──────────────────────────────────────────────────────────────╮${RST}"

  for i in "${!ITEMS[@]}"; do
    local num=$((i + 1))
    [ "$i" -eq 4 ] && num=0
    local badge
    badge="$(status_badge "${KINDS[$i]}")"
    if [ "$i" -eq "${selected}" ]; then
      echo "  ${TEAL}│${RST} ${BG_SEL}${BOLD}${PINK} ▸ ${num}) ${WHITE}${ITEMS[$i]}${RST}${BG_SEL} ${badge} ${RST} ${TEAL}│${RST}"
    else
      echo "  ${TEAL}│${RST}   ${GRAY}${num})${RST} ${WHITE}${ITEMS[$i]}${RST} ${badge}  ${TEAL}│${RST}"
    fi
  done

  echo "  ${TEAL}╰──────────────────────────────────────────────────────────────╯${RST}"
  echo ""
  echo "  ${DIM}${GRAY}Use ↑/↓ + Enter, or press 1–4 (0 / q to exit)${RST}"
}

run_selection() {
  local idx="$1"
  tput cnorm 2>/dev/null || true
  clear || true

  case "${idx}" in
    0)
      local venv="${HOME}/.cache/uv-envs/digital-bouquet"
      [ -d "${venv}" ] || "${REPO_ROOT}/digital-bouquet/python/setup_mac.sh"
      (cd "${REPO_ROOT}/digital-bouquet/python" && UV_PROJECT_ENVIRONMENT="${venv}" uv run python main.py --quality preview)
      ;;
    1)
      local bdir="${HOME}/.cache/cpp-builds/digital-bouquet"
      [ -x "${bdir}/digital_bouquet" ] || "${REPO_ROOT}/digital-bouquet/cpp-opengl/setup_mac.sh"
      (cd "${bdir}" && ./digital_bouquet)
      ;;
    2)
      local venv="${HOME}/.cache/uv-envs/christmas-tree"
      [ -d "${venv}" ] || "${REPO_ROOT}/christmas-tree/python/setup_mac.sh"
      (cd "${REPO_ROOT}/christmas-tree/python" && UV_PROJECT_ENVIRONMENT="${venv}" uv run python main.py)
      ;;
    3)
      local bdir="${HOME}/.cache/cpp-builds/christmas-tree"
      [ -x "${bdir}/christmas_tree" ] || "${REPO_ROOT}/christmas-tree/cpp-opengl/setup_mac.sh"
      (cd "${bdir}" && ./christmas_tree)
      ;;
    4)
      cd "${REPO_ROOT}"
      echo "${MINT}✓ Back in parent folder:${RST} $(pwd)"
      exit 0
      ;;
  esac

  cd "${REPO_ROOT}"
  echo ""
  echo "${MINT}✓ Returned to:${RST} ${REPO_ROOT}"
  read -r -p "Press Enter to return to menu..."
}

tput civis 2>/dev/null || true

while true; do
  draw_menu
  IFS= read -rsn1 key

  if [[ "${key}" == $'\x1b' ]]; then
    read -rsn2 -t 0.1 rest || true
    case "${rest}" in
      "[A") selected=$(( (selected + 4) % 5 )) ;;
      "[B") selected=$(( (selected + 1) % 5 )) ;;
    esac
  elif [[ "${key}" == "" ]]; then
    run_selection "${selected}"
    tput civis 2>/dev/null || true
  elif [[ "${key}" == "1" ]]; then
    run_selection 0
    tput civis 2>/dev/null || true
  elif [[ "${key}" == "2" ]]; then
    run_selection 1
    tput civis 2>/dev/null || true
  elif [[ "${key}" == "3" ]]; then
    run_selection 2
    tput civis 2>/dev/null || true
  elif [[ "${key}" == "4" ]]; then
    run_selection 3
    tput civis 2>/dev/null || true
  elif [[ "${key}" == "0" || "${key}" == "q" || "${key}" == "Q" ]]; then
    run_selection 4
  fi
done
