#!/bin/bash
# Build/package only. This script never flashes or scans serial ports.
set -euo pipefail
task_root="$(cd "$(dirname "$0")/.." && pwd)"
task_build="${1:-/tmp/queuecaller-v3-pcb-build}"
if [[ -z "${IDF_PATH:-}" ]]; then source "$HOME/esp/export.sh"; fi
export IDF_COMPONENT_MANAGER=0
idf.py -C "$task_root/firmware/ble-status-poc" -B "$task_build" \
  -D "SDKCONFIG=$task_build/sdkconfig" \
  -D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.v3' build
python3 "$task_root/tools/package_v3_firmware.py" "$task_build"
