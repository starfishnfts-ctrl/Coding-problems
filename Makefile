CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude -Itests

BUILD := build
TEST_BIN := $(BUILD)/test_xor_paths
SOURCES := src/xor_paths.cpp tests/test_xor_paths.cpp

.PHONY: test coverage clean

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(SOURCES) include/xor_paths.h tests/test_framework.h tests/brute_force.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

# Line coverage of src/ and include/ via gcov.
coverage:
	@mkdir -p $(BUILD)/coverage
	$(CXX) -std=c++17 -O0 -g --coverage -Iinclude -Itests -c src/xor_paths.cpp -o $(BUILD)/coverage/xor_paths.o
	$(CXX) -std=c++17 -O0 -g --coverage -Iinclude -Itests -c tests/test_xor_paths.cpp -o $(BUILD)/coverage/test_xor_paths.o
	$(CXX) --coverage $(BUILD)/coverage/*.o -o $(BUILD)/coverage/test_xor_paths
	./$(BUILD)/coverage/test_xor_paths > /dev/null
	gcov -r -o $(BUILD)/coverage $(SOURCES) | grep -A1 -E "xor_paths\.(cpp|h)'"

clean:
	rm -rf $(BUILD)
