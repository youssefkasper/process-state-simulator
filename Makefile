CC = gcc
AR = ar
ARFLAGS = rcs
CPPFLAGS = -Iinclude -Itests/support
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
SANITIZER_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR = build
CORE_OBJECTS = $(BUILD_DIR)/process_table.o $(BUILD_DIR)/cpu_operations.o
CORE_LIBRARY = $(BUILD_DIR)/libprocess_core.a
TEST_DOUBLE_OBJECT = $(BUILD_DIR)/tests/state_test_double.o
PROCESS_TABLE_TEST = $(BUILD_DIR)/tests/test_process_table
CPU_TEST = $(BUILD_DIR)/tests/test_cpu_operations

.PHONY: all test sanitize clean

all: $(CORE_LIBRARY)

$(CORE_LIBRARY): $(CORE_OBJECTS) | $(BUILD_DIR)
	$(AR) $(ARFLAGS) $@ $^

$(BUILD_DIR)/process_table.o: src/process_table.c include/process.h include/process_table.h include/state.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/cpu_operations.o: src/cpu_operations.c include/process.h include/process_table.h include/cpu_operations.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/state_test_double.o: tests/support/state_test_double.c tests/support/state_test_double.h include/process.h include/state.h | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_process_table.o: tests/test_process_table.c include/process.h include/process_table.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_cpu_operations.o: tests/test_cpu_operations.c include/process.h include/process_table.h include/cpu_operations.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(PROCESS_TABLE_TEST): $(BUILD_DIR)/tests/test_process_table.o $(TEST_DOUBLE_OBJECT) $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(CPU_TEST): $(BUILD_DIR)/tests/test_cpu_operations.o $(TEST_DOUBLE_OBJECT) $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(BUILD_DIR) $(BUILD_DIR)/tests:
	mkdir -p $@

test: $(PROCESS_TABLE_TEST) $(CPU_TEST)
	./$(PROCESS_TABLE_TEST)
	./$(CPU_TEST)

sanitize:
	$(MAKE) BUILD_DIR="$(BUILD_DIR)/sanitize" CFLAGS="$(CFLAGS) -g $(SANITIZER_FLAGS)" LDFLAGS="$(LDFLAGS) $(SANITIZER_FLAGS)" test

clean:
	rm -rf "$(BUILD_DIR)"
