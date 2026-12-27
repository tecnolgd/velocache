CC = g++
CFLAGS = -I./include -O3 -Wall # '-O3' tells the compiler to optimize for MAX SPEED
# 'Wall'adds useful warnings for keeping the code clean

# defining the headers to make the Makefile track changes
DEPS = include/cache.hpp include/common.hpp include/protocol.hpp include/utils.hpp

BUILD_DIR = build

all: $(BUILD_DIR) v_server v_cli v_bench
# 'all' target ensures '/build` exists before compiling

# create '/build' if it doesn't exists
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

v_server: src/cache.cpp src/storage.cpp src/protocol.cpp apps/server.cpp utils/input_validation.cpp $(DEPS)
	$(CC) $(CFLAGS) -pthread src/cache.cpp src/storage.cpp src/protocol.cpp apps/server.cpp utils/input_validation.cpp -o $(BUILD_DIR)/v_server

v_cli: src/protocol.cpp src/storage.cpp apps/cli.cpp utils/input_validation.cpp $(DEPS)
	$(CC) $(CFLAGS) apps/cli.cpp src/storage.cpp src/protocol.cpp utils/input_validation.cpp -o $(BUILD_DIR)/v_cli

v_bench: src/cache.cpp utils/metrics.cpp tests/benchmark.cpp $(DEPS)
	$(CC) $(CFLAGS) src/cache.cpp utils/metrics.cpp tests/benchmark.cpp -o $(BUILD_DIR)/v_bench

clean:
	rm -rf $(BUILD_DIR)/*
	@echo "Cleaned $(BUILD_DIR) directory."

# 'cmake-build' is a separate directory from '$(BUILD_DIR)' because it holds
# CMake's own cache plus the fetched GoogleTest sources (see CMakeLists.txt),
# which the Makefile-driven build doesn't need or know about.
# 'cmake-build-tsan' is used whenever you modify locks or add multi-threaded code to verify zero data races.
TEST_BUILD_DIR = cmake-build
TSAN_BUILD_DIR = cmake-build-tsan

test:
	cmake -S . -B $(TEST_BUILD_DIR) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(TEST_BUILD_DIR)
	ctest --test-dir $(TEST_BUILD_DIR) --output-on-failure

test-tsan:
	cmake -S . -B $(TSAN_BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_FLAGS="-fsanitize=thread -g -O1 -fPIE" \
		-DCMAKE_EXE_LINKER_FLAGS="-fsanitize=thread -pie"
	cmake --build $(TSAN_BUILD_DIR)
	setarch $$(uname -m) -R ctest --test-dir $(TSAN_BUILD_DIR) --output-on-failure

.PHONY: all clean test test-tsan # used to treat 'all', 'clean' and 'test' as commands and not files
