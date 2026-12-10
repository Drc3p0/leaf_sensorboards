#!/usr/bin/env bash
# Double-click me: compiles leaf_firmware in the portable (rail on, sensors sleep in software)
# configuration, flashes the Feather ESP32 V2, and shows the serial output.
# Log: arduino/build.log
cd "$(dirname "$0")"
chmod +x build.sh
{
  echo "=== build started $(date) ==="
  ./build.sh feather flash 1
  echo "=== exited (status $?) $(date) ==="
} 2>&1 | tee build.log
