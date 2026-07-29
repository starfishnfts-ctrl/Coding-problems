CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude -Itests
COVFLAGS := -std=c++17 -O0 -g --coverage -Iinclude -Itests

BUILD := build
COV := $(BUILD)/coverage
LIB_SOURCES := src/xor_paths.cpp src/xor_walks.cpp
TEST_SOURCES := tests/test_xor_paths.cpp tests/test_xor_walks.cpp
HEADERS := include/xor_paths.h include/xor_walks.h tests/test_framework.h \
           tests/brute_force.h tests/brute_walks.h
BINARIES := $(BUILD)/test_xor_paths $(BUILD)/test_xor_walks

.PHONY: test coverage clean

test: $(BINARIES)
	@for binary in $(BINARIES); do echo "== $$binary"; ./$$binary || exit 1; done

$(BUILD)/test_%: tests/test_%.cpp src/%.cpp $(LIB_SOURCES) $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< $(LIB_SOURCES) -o $@

# Line coverage of src/ and include/ via gcov.
coverage:
	@mkdir -p $(COV)
	@for source in $(LIB_SOURCES) $(TEST_SOURCES); do \
	  name=$$(basename $$source .cpp); \
	  $(CXX) $(COVFLAGS) -c $$source -o $(COV)/$$name.o || exit 1; \
	done
	$(CXX) --coverage $(COV)/xor_paths.o $(COV)/xor_walks.o $(COV)/test_xor_paths.o -o $(COV)/run_paths
	$(CXX) --coverage $(COV)/xor_paths.o $(COV)/xor_walks.o $(COV)/test_xor_walks.o -o $(COV)/run_walks
	./$(COV)/run_paths > /dev/null
	./$(COV)/run_walks > /dev/null
	gcov -r -o $(COV) $(LIB_SOURCES) | grep -A1 -E "xor_(paths|walks)\.(cpp|h)'"

clean:
	rm -rf $(BUILD) *.gcov
