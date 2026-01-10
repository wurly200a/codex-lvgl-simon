#!/usr/bin/env bash
set -euo pipefail

: "${DEV:=/dev/ttyACM0}"
: "${IMAGE:=ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5:latest}"
: "${WORKDIR:=/workspaces/codex-lvgl-simon}"
: "${SRC_DIR:=src}"

GID="$(stat -c '%g' "${DEV}" 2>/dev/null || echo "")"
if [[ -z "${GID}" ]]; then
  echo "ERROR: device ${DEV} not found. Set DEV=/dev/ttyACM0 (or ttyUSB0)." >&2
  exit 1
fi

DOCKER_RUN_BASE=(
  docker run --rm -t
  -v "$(pwd):${WORKDIR}"
  -w "${WORKDIR}/${SRC_DIR}"
  --device="${DEV}"
  --group-add "${GID}"
  "${IMAGE}"
)
