#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

"${DOCKER_RUN_BASE[@]}" bash -lc "source /opt/esp-idf/export.sh >/dev/null 2>&1 && idf.py -p ${DEV} flash"
