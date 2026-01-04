# Unix Build System

This directory contains build scripts and Makefile for Unix-like systems (Linux, macOS).

## Build Methods

### 1. Makefile (Recommended)

Use the new Makefile for more flexible and maintainable builds:

```bash
# Build release version (default)
make

# Build debug version
make debug

# Build and run release version
make run

# Build and run debug version with arguments
make run CONFIG=Debug ARGS='vulkan_phy=NVIDIA'

# Clean build directories
make clean

# Show help
make help

# Show current configuration
make print-config
```

#### Available Targets:
- `all` / `build` - Build the project (default: Release)
- `run` - Build and run the project
- `debug` - Build debug version
- `release` - Build release version
- `clean` - Remove build directories
- `help` - Show help message
- `print-config` - Show current configuration

#### Variables:
- `CONFIG=Debug|Release` - Build configuration (default: Release)
- `NO_RUN=1` - Skip running after build (useful for VS Code tasks)
- `ARGS='...'` - Arguments to pass to executable when using `run` target

### 2. Shell Script (Legacy)

The original shell script is still available for compatibility:

```bash
# Build and run release version
./build_unix.sh

# Build debug version without running
CONFIG=Debug NO_RUN=1 ./build_unix.sh

# Build and run with arguments
./build_unix.sh vulkan_phy=NVIDIA
```

## VS Code Integration

VS Code tasks are available for both build systems:

### Makefile-based tasks:
- `make-debug` - Build debug version
- `make-release` - Build release version
- `make-run-debug` - Build and run debug version
- `make-run-release` - Build and run release version
- `make-clean` - Clean build directories

### Shell script-based tasks (legacy):
- `build-unix-debug` - Build debug version using shell script
- `build-unix-release` - Build release version using shell script

## Requirements

- C++20 compatible compiler (g++ or clang++)
- Vulkan SDK
- SDL3 development libraries
- pkg-config

## Output

Build artifacts are placed in:
- `./Debug/vulkantest.exe` - Debug build
- `./Release/vulkantest.exe` - Release build