#!/usr/bin/env bash
# Double-click me: compile-checks leaf_firmware for the Metro RP2350 in both
# configurations without flashing anything. To flash a Metro, plug it in and
# run:  ./build.sh metro flash 1     (or 2 for low power, with a rail switch)
cd "$(dirname "$0")"
chmod +x build.sh
{
  echo "=== metro compile check $(date) ==="
  ./build.sh metro "" 1 && ./build.sh metro "" 2
  echo "=== exited (status $?) $(date) ==="
} 2>&1 | tee build_metro.log
