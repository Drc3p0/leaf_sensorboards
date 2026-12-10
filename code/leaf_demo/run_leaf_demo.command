#!/usr/bin/env bash
# Double-click me: flashes the Feather ESP32 V2 with leaf_demo and shows the
# live readings. Output is also written to leaf_demo.log next to this file.
cd "$(dirname "$0")"
chmod +x flash.sh
echo "=== leaf_demo run started $(date) ===" | tee leaf_demo.log
./flash.sh 2>&1 | tee -a leaf_demo.log
echo "=== flash.sh exited (status ${PIPESTATUS[0]}) $(date) ===" | tee -a leaf_demo.log
