#!/usr/bin/env bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
nohup /usr/bin/python3 "${SCRIPT_DIR}/studio_gui.py" >/dev/null 2>&1 &
