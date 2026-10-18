# Thin wrapper around CMake.
#   make            configure + build (Debug)
#   make run        build and run
#   make release    configure + build (Release) into build-release/
#   make clean      remove build artifacts (keeps fetched deps)
#   make distclean  remove build directories entirely

BUILD_TYPE ?= Debug
BUILD_DIR  ?= build
TARGET     := BulletCaster
JOBS       ?= $(shell nproc 2>/dev/null || echo 4)

.PHONY: all configure build run release run-release clean distclean

all: build

$(BUILD_DIR)/CMakeCache.txt:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

configure: $(BUILD_DIR)/CMakeCache.txt

build: configure
	cmake --build $(BUILD_DIR) -j $(JOBS)

run: build
	cd $(BUILD_DIR) && ./$(TARGET)

release:
	$(MAKE) build BUILD_TYPE=Release BUILD_DIR=build-release

run-release:
	$(MAKE) run BUILD_TYPE=Release BUILD_DIR=build-release

clean:
	-cmake --build $(BUILD_DIR) --target clean

distclean:
	rm -rf build build-release
