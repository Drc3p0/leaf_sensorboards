#!/usr/bin/env bash
# Compile (and optionally flash + monitor) leaf_firmware with arduino-cli.
#
#   ./build.sh feather [flash] [mode]   Adafruit Feather ESP32 V2
#   ./build.sh metro   [flash] [mode]   Adafruit Metro RP2350
#   ./build.sh all                      compile both, flash nothing
#
# mode is 0 (always-on), 1 (sensor-sleep, default) or 2 (rail-cycle).
# Uses the arduino-cli bundled with Arduino IDE 2.x if none is on PATH,
# and the cores already installed in ~/Library/Arduino15.
set -euo pipefail
cd "$(dirname "$0")"

find_cli() {
  if command -v arduino-cli >/dev/null 2>&1; then echo arduino-cli; return; fi
  for p in "/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" \
           "$HOME/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"; do
    [[ -x "$p" ]] && { echo "$p"; return; }
  done
  echo "error: arduino-cli not found. Install Arduino IDE 2.x or 'brew install arduino-cli'." >&2
  exit 1
}
CLI=$(find_cli)

TARGET=${1:-all}
FLASH=${2:-}
MODE=${3:-1}

EXTRA_DEFS=""
fqbn_for() {
  case "$1" in
    feather) echo "esp32:esp32:adafruit_feather_esp32_v2:UploadSpeed=230400" ;;
    metro)
      if "$CLI" board listall 2>/dev/null | grep -q 'rp2040:rp2040:adafruit_metro_rp2350'; then
        echo "rp2040:rp2040:adafruit_metro_rp2350"
      else
        # Older arduino-pico cores (4.4.x) predate the Metro RP2350. Compile for the
        # generic RP2350 target and force the Metro pin map. Update the core
        # (Boards Manager > Raspberry Pi Pico/RP2040/RP2350) for a proper Metro build.
        echo "rp2040:rp2040:generic_rp2350"
      fi ;;
    *) echo "error: unknown target '$1' (feather|metro|all)" >&2; exit 1 ;;
  esac
}

find_port() {
  local ports=()
  for p in /dev/cu.usbserial* /dev/cu.usbmodem* /dev/cu.SLAB_USBtoUART* /dev/ttyUSB* /dev/ttyACM*; do
    [[ -e "$p" ]] && ports+=("$p")
  done
  if [[ ${#ports[@]} -eq 1 ]]; then echo "${ports[0]}"
  elif [[ ${#ports[@]} -eq 0 ]]; then echo "error: no serial port found, is the board plugged in?" >&2; exit 1
  else echo "error: several serial ports (${ports[*]}), unplug the others" >&2; exit 1; fi
}

compile() {
  local t=$1 fqbn; fqbn=$(fqbn_for "$t")
  EXTRA_DEFS=""
  if [[ "$fqbn" == *generic_rp2350 ]]; then
    echo "warning: this arduino-pico core has no Metro RP2350 entry; compiling for generic_rp2350 with Metro pins forced"
    EXTRA_DEFS="-DLEAF_BOARD_METRO_RP2350"
  fi
  echo "== compiling leaf_firmware for $t ($fqbn), POWER_MODE=$MODE"
  "$CLI" compile --fqbn "$fqbn" \
    --build-property "compiler.cpp.extra_flags=-DPOWER_MODE=$MODE $EXTRA_DEFS" \
    --output-dir "build/$t" leaf_firmware
}

if [[ "$TARGET" == all ]]; then
  compile feather
  compile metro
  exit 0
fi

compile "$TARGET"

if [[ "$FLASH" == flash ]]; then
  PORT=$(find_port)
  echo "== flashing $TARGET on $PORT"
  "$CLI" upload -p "$PORT" --fqbn "$(fqbn_for "$TARGET")" --input-dir "build/$TARGET" leaf_firmware
  echo "== monitor (Ctrl-C to stop)"
  sleep 1
  exec "$CLI" monitor -p "$PORT" -c baudrate=115200
fi
