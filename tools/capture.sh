#!/usr/bin/env bash
set -euo pipefail

OUT_DIR="${OUT_DIR:-captures}"
FORMAT="${FORMAT:-jpg}"          # jpg or png
RES="${RES:-1280x720}"
CAM="${CAM:-}"                   # /dev/video0 etc
WARMUP_SEC="${WARMUP_SEC:-2}"    # 0で無効
SKIP_FRAMES="${SKIP_FRAMES:-30}" # fswebcam用

mkdir -p "${OUT_DIR}"

# Auto-detect camera device if not specified
if [[ -z "${CAM}" ]]; then
  for d in /dev/video*; do
    [[ -r "$d" ]] || continue
    CAM="$d"
    break
  done
fi
[[ -n "${CAM}" ]] || { echo "ERROR: camera device not found. Set CAM=/dev/video0" >&2; exit 1; }

# Focus control (optional)
#   FOCUS_MODE=auto  (default) : continuous AF on
#   FOCUS_MODE=manual          : continuous AF off + set FOCUS_ABS
#   FOCUS_ABS=0..255
FOCUS_MODE="${FOCUS_MODE:-auto}"
FOCUS_ABS="${FOCUS_ABS:-80}"

if command -v v4l2-ctl >/dev/null 2>&1; then
  if [[ "${FOCUS_MODE}" == "manual" ]]; then
    v4l2-ctl -d "${CAM}" -c focus_automatic_continuous=0 >/dev/null 2>&1 || true
    v4l2-ctl -d "${CAM}" -c focus_absolute="${FOCUS_ABS}" >/dev/null 2>&1 || true
  else
    v4l2-ctl -d "${CAM}" -c focus_automatic_continuous=1 >/dev/null 2>&1 || true
  fi
fi

TS="$(date +%Y%m%d-%H%M%S)"
OUT="${OUT_DIR}/capture-${TS}.${FORMAT}"
LATEST="${OUT_DIR}/latest.${FORMAT}"

echo "Camera: ${CAM}"
echo "Output: ${OUT}"

# Try to enable autofocus if v4l2-ctl exists and control is present (best-effort)
if command -v v4l2-ctl >/dev/null 2>&1; then
  if v4l2-ctl -d "${CAM}" --list-ctrls 2>/dev/null | grep -qE 'focus_auto'; then
    v4l2-ctl -d "${CAM}" -c focus_auto=1 >/dev/null 2>&1 || true
  fi
fi

if command -v ffmpeg >/dev/null 2>&1; then
  # Warm up by capturing a couple of frames, then keep the last one
  tmp_dir="$(mktemp -d)"
  trap 'rm -rf "${tmp_dir}"' EXIT

  # capture 2 frames at 1fps over WARMUP_SEC seconds (minimum 2 seconds recommended)
  dur="${WARMUP_SEC}"
  if [[ "${dur}" -lt 2 ]]; then dur=2; fi

  ffmpeg -hide_banner -loglevel error \
    -f video4linux2 -video_size "${RES}" -i "${CAM}" \
    -t "${dur}" -vf "fps=1" -q:v 2 -y "${tmp_dir}/frame-%02d.${FORMAT}"

  last="$(ls -1 "${tmp_dir}"/frame-* 2>/dev/null | tail -n 1 || true)"
  [[ -n "${last}" ]] || { echo "ERROR: ffmpeg produced no frames" >&2; exit 1; }

  cp -f "${last}" "${OUT}"

elif command -v fswebcam >/dev/null 2>&1; then
  # Skip initial frames so AF/AE can settle
  fswebcam -d "${CAM}" -r "${RES}" --skip "${SKIP_FRAMES}" --no-banner "${OUT}"
else
  echo "ERROR: neither ffmpeg nor fswebcam is installed." >&2
  exit 1
fi

ln -sfn "$(basename "${OUT}")" "${LATEST}"
echo "OK: ${OUT}"
echo "Latest: ${LATEST}"
