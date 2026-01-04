#!/bin/bash

# Build script for MinGW cross-compilation on WSL2
# Builds Windows executable using x86_64-w64-mingw32-g++-win32

set -euo pipefail

PROJECT_NAME=vulkantest
CONFIG="${CONFIG:-Release}"

cd "$(dirname "$0")"

# Check for MinGW compiler
if ! command -v x86_64-w64-mingw32-g++-win32 &> /dev/null; then
  echo "Error: MinGW cross-compiler not found."
  echo "Install it with: sudo apt install g++-mingw-w64-x86-64"
  exit 1
fi

# Set default paths if not specified
export VULKAN_SDK_WIN="${VULKAN_SDK_WIN:-/mnt/c/VulkanSDK/1.4.335.0}"
export SDL3_WIN="${SDL3_WIN:-/mnt/c/build/SDL3}"

# Verify paths exist
if [ ! -d "$VULKAN_SDK_WIN" ]; then
  echo "Warning: Vulkan SDK not found at $VULKAN_SDK_WIN"
  echo "Set VULKAN_SDK_WIN environment variable to your Windows Vulkan SDK path"
fi

if [ ! -d "$SDL3_WIN" ]; then
  echo "Warning: SDL3 not found at $SDL3_WIN"
  echo "Set SDL3_WIN environment variable to your Windows SDL3 build path"
fi

# Delegate compilation to the Makefile
# Use -j for parallel compilation (nproc returns the number of CPU cores)
make -j"$(nproc)" -f Makefile.mingw CONFIG="$CONFIG" build

# Copy DLLs
make -f Makefile.mingw CONFIG="$CONFIG" copy-dlls

# If NO_RUN is set, skip running the executable
if [ -n "${NO_RUN:-}" ]; then
  exit 0
fi

# Run the executable
# Convert WSL path to Windows path for proper execution
WIN_TARGET_DIR=$(wslpath -w "$(pwd)/mingw-$CONFIG")
echo "Running $PROJECT_NAME.exe in $WIN_TARGET_DIR ..."
cmd.exe /C "cd /D $WIN_TARGET_DIR && $PROJECT_NAME.exe vulkan_phy=NVIDIA $*" || true
