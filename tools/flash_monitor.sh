#!/usr/bin/env bash
set -euo pipefail
"$(dirname "$0")/build.sh"
"$(dirname "$0")/flash.sh"
DUR="${DUR:-40}" "$(dirname "$0")/monitor.sh"
