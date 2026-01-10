#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

LOG_DIR="${LOG_DIR:-logs}"
DUR="${DUR:-60}"

mkdir -p "${LOG_DIR}"
TS="$(date +%Y%m%d-%H%M%S)"
OUT="${LOG_DIR}/monitor-${TS}.log"

echo "Logging to ${OUT}"
"${DOCKER_RUN_BASE[@]}" bash -lc "source /opt/esp-idf/export.sh >/dev/null 2>&1 && timeout ${DUR}s idf.py -p ${DEV} monitor" | tee "${OUT}"
