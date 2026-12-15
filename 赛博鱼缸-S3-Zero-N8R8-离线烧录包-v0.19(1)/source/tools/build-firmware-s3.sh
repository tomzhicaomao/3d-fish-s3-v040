#!/usr/bin/env bash
set -euo pipefail

# One-click ESP32-S3 firmware build script for macOS / Linux (requires arduino-cli)
# Usage:
#   ./build-firmware-s3.sh            # Build Waveshare ESP32-S3-Zero N8R8 (8MB Dual-OTA)
#   ./build-firmware-s3.sh --n16r8    # Build ESP32-S3 N16R8 (16MB)

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

N16R8=0
if [[ "${1:-}" == "--n16r8" ]]; then
  N16R8=1
fi

python3 "${SCRIPT_DIR}/build-control-page.py" --check

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "Error: arduino-cli not found. Install via 'brew install arduino-cli' (macOS) or https://arduino.github.io/arduino-cli/" >&2
  exit 1
fi

if [[ "${N16R8}" -eq 1 ]]; then
  FLASH="16M"
  VARIANT="n16r8"
  RELEASE_NAME="s3-n16r8-v0.40-p1p2"
  SKETCH_DIR="${PROJECT_ROOT}/firmware/CyberAquariumS3N16R8"
else
  FLASH="8M"
  VARIANT="n8r8"
  RELEASE_NAME="s3-v0.40-p1p2"
  SKETCH_DIR="${PROJECT_ROOT}/firmware/CyberAquariumS3"
fi

BUILD_DIR="/tmp/cyber-aquarium-s3-${VARIANT}-build"
RELEASE_DIR="${PROJECT_ROOT}/firmware/releases/${RELEASE_NAME}"
LOG_DIR="${PROJECT_ROOT}/.build"
mkdir -p "${BUILD_DIR}" "${RELEASE_DIR}" "${LOG_DIR}"

FQBN="esp32:esp32:esp32s3:CPUFreq=240,FlashSize=${FLASH},FlashMode=qio,PartitionScheme=custom,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc"

echo "Building CyberAquarium S3 (${VARIANT}) with FQBN=${FQBN}..."
arduino-cli compile \
  --fqbn "${FQBN}" \
  --jobs 4 \
  --warnings default \
  --build-path "${BUILD_DIR}" \
  --output-dir "${RELEASE_DIR}" \
  --build-property "upload.maximum_size=3866624" \
  "${SKETCH_DIR}" 2>&1 | tee "${LOG_DIR}/compile-s3-${VARIANT}.log"

echo "Compiled S3 ${VARIANT} firmware successfully: ${RELEASE_DIR}"
