CC = gcc
AR = ar
ARFLAGS = rcs
CPPFLAGS = -Iinclude
TEST_CPPFLAGS = $(CPPFLAGS) -Itests/support
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
SANITIZER_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR = build
CORE_OBJECTS = $(BUILD_DIR)/process_table.o $(BUILD_DIR)/cpu_operations.o
CORE_LIBRARY = $(BUILD_DIR)/libprocess_core.a
STATE_OBJECT = $(BUILD_DIR)/state.o
SUSPENSION_OBJECT = $(BUILD_DIR)/suspension_operations.o
PRODUCTION_OBJECTS = $(BUILD_DIR)/main.o $(BUILD_DIR)/cli.o $(CORE_OBJECTS) $(STATE_OBJECT) $(SUSPENSION_OBJECT)
SIMULATOR = $(BUILD_DIR)/process_state_simulator
TEST_DOUBLE_OBJECT = $(BUILD_DIR)/tests/state_test_double.o
SUSPENSION_TEST_DOUBLE_OBJECT = $(BUILD_DIR)/tests/suspension_test_double.o
PROCESS_TABLE_TEST = $(BUILD_DIR)/tests/test_process_table
CPU_TEST = $(BUILD_DIR)/tests/test_cpu_operations
STATE_TEST = $(BUILD_DIR)/tests/test_state
SUSPENSION_TEST = $(BUILD_DIR)/tests/test_suspension_operations
INTEGRATION_TEST = $(BUILD_DIR)/tests/test_integration
CLI_TEST = $(BUILD_DIR)/tests/test_cli

.PHONY: all test sanitize clean

all: $(SIMULATOR)

$(SIMULATOR): $(PRODUCTION_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(CORE_LIBRARY): $(CORE_OBJECTS) | $(BUILD_DIR)
	$(AR) $(ARFLAGS) $@ $^

$(BUILD_DIR)/process_table.o: src/process_table.c include/process.h include/process_table.h include/state.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/cpu_operations.o: src/cpu_operations.c include/process.h include/process_table.h include/cpu_operations.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/state.o: src/state.c include/process.h include/state.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/suspension_operations.o: src/suspension_operations.c include/process.h include/process_table.h include/suspension_operations.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/main.o: src/main.c include/process.h include/process_table.h include/cli.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/cli.o: src/cli.c include/process.h include/process_table.h include/state.h include/cpu_operations.h include/suspension_operations.h include/cli.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/state_test_double.o: tests/support/state_test_double.c tests/support/state_test_double.h include/process.h include/state.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/suspension_test_double.o: tests/support/suspension_test_double.c include/process.h include/process_table.h include/suspension_operations.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/cli_test_main.o: tests/support/cli_test_main.c include/process.h include/process_table.h include/cli.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_process_table.o: tests/test_process_table.c include/process.h include/process_table.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_cpu_operations.o: tests/test_cpu_operations.c include/process.h include/process_table.h include/cpu_operations.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_state.o: tests/test_state.c include/process.h include/state.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_suspension_operations.o: tests/test_suspension_operations.c include/process.h include/process_table.h include/suspension_operations.h tests/support/state_test_double.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/test_integration.o: tests/test_integration.c include/process.h include/process_table.h include/cpu_operations.h include/suspension_operations.h | $(BUILD_DIR)/tests
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(PROCESS_TABLE_TEST): $(BUILD_DIR)/tests/test_process_table.o $(TEST_DOUBLE_OBJECT) $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(CPU_TEST): $(BUILD_DIR)/tests/test_cpu_operations.o $(TEST_DOUBLE_OBJECT) $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(STATE_TEST): $(BUILD_DIR)/tests/test_state.o $(STATE_OBJECT)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(SUSPENSION_TEST): $(BUILD_DIR)/tests/test_suspension_operations.o $(SUSPENSION_OBJECT) $(TEST_DOUBLE_OBJECT) $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(INTEGRATION_TEST): $(BUILD_DIR)/tests/test_integration.o $(CORE_LIBRARY) $(STATE_OBJECT) $(SUSPENSION_OBJECT)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(CLI_TEST): $(BUILD_DIR)/tests/cli_test_main.o $(TEST_DOUBLE_OBJECT) $(SUSPENSION_TEST_DOUBLE_OBJECT) $(BUILD_DIR)/cli.o $(CORE_LIBRARY)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

$(BUILD_DIR) $(BUILD_DIR)/tests:
	mkdir -p $@

test: $(PROCESS_TABLE_TEST) $(CPU_TEST) $(STATE_TEST) $(SUSPENSION_TEST) $(INTEGRATION_TEST) $(CLI_TEST) $(SIMULATOR)
	./$(PROCESS_TABLE_TEST)
	./$(CPU_TEST)
	./$(STATE_TEST)
	./$(SUSPENSION_TEST)
	./$(INTEGRATION_TEST)
	sh tests/cli_checks.sh ./$(CLI_TEST) $(BUILD_DIR)/tests/cli-output
	sh tests/cli_checks.sh ./$(SIMULATOR) $(BUILD_DIR)/tests/production-cli-output

sanitize:
	$(MAKE) BUILD_DIR="$(BUILD_DIR)/sanitize" CFLAGS="$(CFLAGS) -g $(SANITIZER_FLAGS)" LDFLAGS="$(LDFLAGS) $(SANITIZER_FLAGS)" test

clean:
	rm -rf "$(BUILD_DIR)"
