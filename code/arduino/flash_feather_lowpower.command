#!/usr/bin/env bash
# Double-click me: compiles leaf_firmware in the low power (rail off + deep sleep between readings)
# configuration, flashes the Feather ESP32 V2, and shows the serial output.
# Log: arduino/build.log
cd "$(dirname "$0")"
chmod +x build.sh
{
  echo "=== build started $(date) ==="
  ./build.sh feather flash 2
  echo "=== exited (status $?) $(date) ==="
} 2>&1 | tee build.log
