BUILD_DIR ?= build_juce
CMAKE ?= cmake
BUILD_TYPE ?= Release

.PHONY: help configure configure-debug configure-release build build-debug build-release rebuild clean

help:
	@echo "MiniAcid root build targets:"
	@echo "  make configure         - Configure CMake (BUILD_TYPE=$(BUILD_TYPE), BUILD_DIR=$(BUILD_DIR))"
	@echo "  make configure-debug   - Configure Debug build"
	@echo "  make configure-release - Configure Release build"
	@echo "  make build             - Build configured target"
	@echo "  make build-debug       - Configure + build Debug"
	@echo "  make build-release     - Configure + build Release"
	@echo "  make rebuild           - Remove build dir, then configure + build"
	@echo "  make clean             - Remove build directory ($(BUILD_DIR))"

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

configure-debug:
	$(MAKE) configure BUILD_TYPE=Debug

configure-release:
	$(MAKE) configure BUILD_TYPE=Release

build:
	$(CMAKE) --build $(BUILD_DIR) --config $(BUILD_TYPE)

build-debug:
	$(MAKE) configure-debug
	$(MAKE) build BUILD_TYPE=Debug

build-release:
	$(MAKE) configure-release
	$(MAKE) build BUILD_TYPE=Release

rebuild:
	rm -rf $(BUILD_DIR)
	$(MAKE) configure
	$(MAKE) build

clean:
	rm -rf $(BUILD_DIR)
