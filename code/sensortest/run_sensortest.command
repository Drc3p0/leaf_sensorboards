#!/usr/bin/env bash
# Double-click me: flashes the Feather ESP32 V2 with sensortest and tails the log.
# Output is also written to sensortest.log next to this file.
cd "$(dirname "$0")"
chmod +x flash.sh
echo "=== sensortest run started $(date) ===" | tee sensortest.log
./flash.sh 2>&1 | tee -a sensortest.log
echo "=== flash.sh exited (status ${PIPESTATUS[0]}) $(date) ===" | tee -a sensortest.log
