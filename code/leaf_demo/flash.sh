#!/usr/bin/env bash
# Flash the leaf_demo live-readings firmware onto a Feather ESP32 V2 over its USB port,
# then stay attached to the console (readings print there).
#
#   ./flash.sh [port]        compile, flash, tail logs
#   ./flash.sh logs [port]   tail logs without reflashing
#
# Shares the repo-root ./.venv that the main flash.sh bootstraps.
set -euo pipefail
cd "$(dirname "$0")"

CMD=flash
if [[ "${1:-}" == "logs" ]]; then
  CMD=logs
  shift
fi

# Same venv bootstrap as ../flash.sh — rebuilt if made with the wrong python.
PY_OK='import sys; sys.exit(0 if (3,9) <= sys.version_info[:2] <= (3,13) else 1)'
find_python() {
  for py in python3.13 python3.12 python3.11 python3.10 python3; do
    if command -v "$py" >/dev/null 2>&1 && "$py" -c "$PY_OK" 2>/dev/null; then
      echo "$py"
      return
    fi
  done
  echo "error: no Python 3.9-3.13 found. Try: brew install python@3.13" >&2
  exit 1
}
if [[ -d ../.venv ]] && ! ../.venv/bin/python -c "$PY_OK" 2>/dev/null; then
  echo "Recreating ../.venv — it was built with an unsupported Python version."
  rm -rf ../.venv
fi
if [[ ! -x ../.venv/bin/esphome ]]; then
  [[ -d ../.venv ]] || "$(find_python)" -m venv ../.venv
  echo "Installing esphome into ../.venv (one-time)..."
  ../.venv/bin/python -m pip install --quiet esphome
fi
ESPHOME=../.venv/bin/esphome

find_port() {
  if [[ $# -ge 1 && -n "${1:-}" ]]; then
    echo "$1"
    return
  fi
  local ports=()
  # macOS: prefer /dev/cu.* (doesn't block on carrier detect) over /dev/tty.*
  for p in /dev/cu.usbserial* /dev/cu.usbmodem* /dev/cu.SLAB_USBtoUART* /dev/ttyUSB* /dev/ttyACM*; do
    [[ -e "$p" ]] && ports+=("$p")
  done
  if [[ ${#ports[@]} -eq 1 ]]; then
    echo "${ports[0]}"
  elif [[ ${#ports[@]} -eq 0 ]]; then
    echo "error: no serial port found — is the Feather plugged in?" >&2
    exit 1
  else
    echo "error: multiple serial ports found (${ports[*]}) — pass one: ./flash.sh ${ports[0]}" >&2
    exit 1
  fi
}
PORT=$(find_port "${1:-}")

if [[ "$CMD" == "logs" ]]; then
  exec "$ESPHOME" logs --device "$PORT" leaf_demo.yaml
fi

# Feather V2 has a real USB-serial chip with DTR/RTS reset wiring, so esphome
# can enter the bootloader and reboot by itself — no buttons, no jumpers.
exec "$ESPHOME" run --device "$PORT" leaf_demo.yaml
