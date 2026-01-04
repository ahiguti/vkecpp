#!/bin/bash

set -euo pipefail

PROJECT_NAME=vulkantest
CONFIG="${CONFIG:-Release}"

cd "$(dirname "$0")"

# Delegate compilation to the Makefile.
# Use -j for parallel compilation (nproc returns the number of CPU cores)
make -j"$(nproc)" CONFIG="$CONFIG" build

# If NO_RUN is set (e.g., when invoked as a VS Code preLaunchTask), skip running the executable.
if [ -n "${NO_RUN:-}" ]; then
  exit 0
fi

exec "./$CONFIG/$PROJECT_NAME.exe" "vulkan_phy=NVIDIA|Apple" "$@"
