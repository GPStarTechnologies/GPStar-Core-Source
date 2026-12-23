#!/bin/bash

# Perform a full compile of all binaries using PlatformIO (pio).
#
# This script compiles only the Neutrona Wand.

BINDIR="../binaries"
SRCDIR="../source"
OUTDIR="wand"
PROJECT_NAME="NeutronaWand"
PROJECT_DIR="$SRCDIR/${PROJECT_NAME}"
PROJECT_TITLE="Neutrona Wand"

# Generates debug-build size reports instead of release firmware with --size.
# Reports are written to PROJECT_DIR/.pio/build/<environment>/sizedata.json.
generate_size_report() {
  local environment="$1"
  local report="${PROJECT_DIR}/.pio/build/${environment}/sizedata.json"

  echo "Generating debug memory report for ${environment}..."
  if ! pio run -e "$environment" --project-dir "$PROJECT_DIR" --target sizedata --jobs 4; then
    echo "ERROR: Memory report generation failed for ${environment}."
    return 1
  fi
  if [ ! -s "$report" ]; then
    echo "ERROR: Memory report not found or empty: ${report}"
    return 1
  fi
}

# Perform the standard clean + build for the target firmware.
build_firmware() {
  local environment="$1"
  local board="$2"

  echo "${PROJECT_TITLE} Binary [${board}] - Building..."
  pio run -e "$environment" --project-dir "$PROJECT_DIR" --target clean
  if pio run -e "$environment" --project-dir "$PROJECT_DIR" --jobs 4; then
    echo "${PROJECT_TITLE} Binary [${board}] - Build succeeded!"
  else
    echo "${PROJECT_TITLE} Binary [${board}] - Build failed!"
    return 1
  fi
}

move_firmware() {
  local source="$1"
  local destination="$2"
  local description="$3"

  if [ -f "$source" ]; then
    mv "$source" "$destination"
    echo "${description} copy completed."
  fi
}

SIZE_REPORT=0
if [ "$#" -gt 0 ]; then
  if [ "$#" -eq 1 ] && [ "$1" = "--size" ]; then
    SIZE_REPORT=1
  fi
fi

if [ "$SIZE_REPORT" -eq 0 ]; then
  mkdir -p ${BINDIR}/${OUTDIR}/extras
fi

# Current build timestamp and major version to be reflected in the build for ESP32.
MJVER="${MJVER:="V6"}"
TIMESTAMP="${TIMESTAMP:=$(date +"%Y%m%d%H%M%S")}"

# Create or update BuildInfo.h with the new build date
BUILDINFO_FILE="${PROJECT_DIR}/include/BuildInfo.h"
echo "Setting Build Timestamp: ${MJVER}_${TIMESTAMP}"
cat <<EOF > "${BUILDINFO_FILE}"
#pragma once
// Reflect the last build date for this binary.
const char* build_date = "${MJVER}_${TIMESTAMP}";
EOF

echo ""

if [ "$SIZE_REPORT" -eq 1 ]; then
  generate_size_report "atmega2560" || exit 1
  generate_size_report "esp32s3" || exit 1
  REPORT_DIR="$(cd "$PROJECT_DIR" && pwd)/.pio/build"
  echo ""
  echo "Memory Reports:"
  echo "  ${REPORT_DIR}/atmega2560/sizedata.json"
  echo "  ${REPORT_DIR}/esp32s3/sizedata.json"
  echo "Distributable binaries were NOT produced via this compile!"
else
  build_firmware "atmega2560" "ATMega" || exit 1
  move_firmware "${PROJECT_DIR}/.pio/build/atmega2560/firmware.hex" "${BINDIR}/${OUTDIR}/${PROJECT_NAME}.hex" "Firmware"
  echo ""

  build_firmware "esp32s3" "ESP32" || exit 1
  move_firmware "${PROJECT_DIR}/.pio/build/esp32s3/firmware.bin" "${BINDIR}/${OUTDIR}/${PROJECT_NAME}II.bin" "Firmware"
  move_firmware "${PROJECT_DIR}/.pio/build/esp32s3/bootloader.bin" "${BINDIR}/${OUTDIR}/extras/${PROJECT_NAME}II-Bootloader.bin" "Bootloader"
  move_firmware "${PROJECT_DIR}/.pio/build/esp32s3/partitions.bin" "${BINDIR}/${OUTDIR}/extras/${PROJECT_NAME}II-Partitions.bin" "Partitions"
  echo ""
fi

rm -f ${PROJECT_DIR}/include/*.h-e
