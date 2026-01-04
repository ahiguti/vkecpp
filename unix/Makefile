# Makefile for vulkantest project
# Usage: make [CONFIG=Debug|Release] [NO_RUN=1]

PROJECT_NAME := vulkantest
CONFIG ?= Release

# Detect OS
UNAME_S := $(shell uname -s)

# Compiler and flags
CXX := g++
CXXSTD := --std=c++20
CXXFLAGS := -g -Wall -Wno-unknown-pragmas -Wno-unused-variable
LDFLAGS :=

# Configuration-specific flags
ifeq ($(CONFIG),Debug)
    CXXFLAGS += -O0 -DDEBUG
else
    CXXFLAGS += -O3 -DNDEBUG
endif

# OS-specific settings
ifeq ($(UNAME_S),Darwin)
    CXX := clang++
    CXXFLAGS += -Wno-nullability-completeness
    LDFLAGS += -lvulkan -lshaderc_shared -Wl,-rpath,$(VULKAN_SDK)/lib
endif

ifeq ($(UNAME_S),Linux)
    CXXFLAGS += -Wno-maybe-uninitialized
    LDFLAGS += -L$(VULKAN_SDK)/lib -lvulkan -lshaderc_shared
endif

# Include directories
INCLUDES := -I$(VULKAN_SDK)/include \
            -I$(VULKAN_SDK)/include/SPIRV-Reflect \
            -I$(VULKAN_SDK)/source/SPIRV-Reflect \
            -I../thirdparty/tinyobjloader \
            -I../thirdparty/stb \
            -I../thirdparty/imgui \
            -I..

# SDL3 flags
SDL3_CFLAGS := $(shell pkg-config sdl3 --cflags)
SDL3_LIBS := $(shell pkg-config sdl3 --libs)

# Source and target
SRCDIR := ../vkecpp
TARGETDIR := ./$(CONFIG)
TARGET := $(TARGETDIR)/$(PROJECT_NAME).exe
OBJDIR := $(TARGETDIR)/obj

SRCS := $(wildcard $(SRCDIR)/*.cpp)
OBJS := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

# Default target
.PHONY: all build run clean debug release

all: build

build: $(TARGET)

-include $(DEPS)

$(TARGET): $(OBJS) | $(TARGETDIR)
	$(CXX) $(CXXSTD) $(CXXFLAGS) \
		$(OBJS) \
		-o $(TARGET) \
		$(SDL3_LIBS) \
		$(LDFLAGS)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) $(CXXSTD) $(CXXFLAGS) \
		$(INCLUDES) \
		$(SDL3_CFLAGS) \
		-MMD -MP \
		-c $< -o $@

$(TARGETDIR):
	mkdir -p $(TARGETDIR)

$(OBJDIR):
	mkdir -p $(OBJDIR)

run: $(TARGET)
ifndef NO_RUN
	cd $(TARGETDIR) && ./$(PROJECT_NAME).exe $(ARGS)
endif

clean:
	rm -rf ./Debug ./Release

debug:
	$(MAKE) CONFIG=Debug

release:
	$(MAKE) CONFIG=Release

# Help target
help:
	@echo "Available targets:"
	@echo "  all/build - Build the project (default: Release)"
	@echo "  run       - Build and run the project"
	@echo "  debug     - Build debug version"
	@echo "  release   - Build release version"
	@echo "  clean     - Remove build directories"
	@echo ""
	@echo "Variables:"
	@echo "  CONFIG=Debug|Release  - Build configuration (default: Release)"
	@echo "  NO_RUN=1             - Skip running after build"
	@echo "  ARGS='...'           - Arguments to pass to executable"
	@echo ""
	@echo "Examples:"
	@echo "  make                 - Build release version"
	@echo "  make debug           - Build debug version"
	@echo "  make run ARGS='vulkan_phy=NVIDIA'"
	@echo "  make CONFIG=Debug NO_RUN=1"

# Print configuration (for debugging)
print-config:
	@echo "Project: $(PROJECT_NAME)"
	@echo "Config: $(CONFIG)"
	@echo "OS: $(UNAME_S)"
	@echo "CXX: $(CXX)"
	@echo "CXXFLAGS: $(CXXFLAGS)"
	@echo "LDFLAGS: $(LDFLAGS)"
	@echo "Target: $(TARGET)"

.PHONY: help print-config
