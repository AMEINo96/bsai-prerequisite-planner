CXX       := g++
CXXFLAGS  := -std=c++11 -Wall -Wextra -g -Iinclude
SANFLAGS  := -fsanitize=address,undefined

BUILD_DIR ?= build
PYTHON ?= python
HEADERS := $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
	EXE_EXT     := .exe
	MKDIR_BUILD := if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)
	RM_BUILD    := if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)
else
	EXE_EXT     :=
	MKDIR_BUILD := mkdir -p $(BUILD_DIR)
	RM_BUILD    := rm -rf $(BUILD_DIR)
endif

TARGET    := $(BUILD_DIR)/bsai_planner$(EXE_EXT)

CORE_SRCS := src/linked_list.cpp \
             src/csv_loader.cpp \
             src/hash_table.cpp \
             src/merge_sort.cpp \
             src/graph.cpp

CORE_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))
MAIN_OBJ  := $(BUILD_DIR)/main.o

TEST_SRCS := tests/test_storage.cpp \
             tests/test_hash_table.cpp \
             tests/test_merge_sort.cpp \
             tests/test_graph.cpp \
             tests/test_edge_cases.cpp \
             tests/test_integration.cpp

TEST_BINS := $(patsubst tests/%.cpp,$(BUILD_DIR)/%$(EXE_EXT),$(TEST_SRCS))

.PHONY: all san test test-san benchmark clean dirs test-cli check-data

all: dirs $(TARGET)

# Keep sanitizer objects separate from normal objects; never reuse mixed flags.
san:
	$(MAKE) BUILD_DIR=build-san CXXFLAGS="$(CXXFLAGS) $(SANFLAGS)" all

dirs:
	@$(MKDIR_BUILD)

$(BUILD_DIR)/%.o: src/%.cpp $(HEADERS) | dirs
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(CORE_OBJS) $(MAIN_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/test_%$(EXE_EXT): tests/test_%.cpp $(CORE_OBJS) $(HEADERS) tests/expected_answers.h | dirs
	$(CXX) $(CXXFLAGS) $< $(CORE_OBJS) -o $@

ifeq ($(OS),Windows_NT)
test: dirs $(TEST_BINS)
	@$(foreach t,$(TEST_BINS),echo === Running $(t) === && $(subst /,\,$(t)) && ) echo All tests passed.
else
test: dirs $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "=== Running $$t ==="; \
		./$$t || exit 1; \
	done
	@echo "All tests passed."
endif

test-san:
	$(MAKE) BUILD_DIR=build-san CXXFLAGS="$(CXXFLAGS) $(SANFLAGS)" test test-cli

test-cli: all
	$(PYTHON) tools/test_cli.py $(TARGET)

check-data:
	$(PYTHON) tools/gen_expected.py --check

benchmark: dirs $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) tools/benchmark_lookup.cpp $(CORE_OBJS) -o $(BUILD_DIR)/benchmark_lookup$(EXE_EXT)

clean:
	@$(RM_BUILD)
