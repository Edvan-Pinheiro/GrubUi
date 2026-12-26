#!/usr/bin/env bash
set -euo pipefail
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ "${1:-}" = "--cli" ] || { [ -z "${DISPLAY:-}" ] && [ -z "${WAYLAND_DISPLAY:-}" ]; }; then
  [ "${1:-}" = "--cli" ] && shift
  exec bash "$DIR/instalar_grubui_boots_cli_linux.sh" "$@"
fi

if python3 -c "import gi; gi.require_version('Gtk', '3.0')" 2>/dev/null; then
  exec python3 "$DIR/scripts/installer_gui.py" --lang en --brand grubui --base-dir "$DIR"
else
  exec bash "$DIR/instalar_grubui_boots_cli_linux.sh" "$@"
fi
