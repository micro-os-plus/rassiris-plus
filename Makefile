# make          build the library, the tests, felix-hex, and assiris
# make test     run the tests and the examples
# make examples run the examples, assemble their sources, and compare the
#               results
# make check    the same as test, with the address and undefined-behaviour sanitizers
# make clean

# Always g++; on macOS this is Apple clang.
CXX = g++
CXXFLAGS ?= -O2 -g
FLAGS = -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Iinclude -MMD -MP
BUILD ?= build

# µTest++, installed by `xpm install`. Its headers are system headers, so
# that the warnings apply only to the code of this project.
MTP = xpacks/@micro-os-plus/micro-test-plus
MTP_FLAGS = -DMICRO_OS_PLUS_MICRO_TEST_PLUS_ENABLED -isystem $(MTP)/include
MTP_OBJECTS = $(patsubst $(MTP)/src/%.cpp,$(BUILD)/micro-test-plus/%.o,$(wildcard $(MTP)/src/*.cpp))

LIB_OBJECTS = $(patsubst src/%.cpp,$(BUILD)/%.o,$(wildcard src/*.cpp))
TEST_OBJECTS = $(patsubst tests/%.cpp,$(BUILD)/tests/%.o,$(wildcard tests/*.cpp))

all: $(BUILD)/felix-tests $(BUILD)/felix-hex $(BUILD)/assiris

$(BUILD)/libfelix.a: $(LIB_OBJECTS)
	$(AR) rcs $@ $^

# The tests must be linked as objects: from a library, the linker would drop
# the suites, which nothing refers to.
$(BUILD)/felix-tests: $(TEST_OBJECTS) $(MTP_OBJECTS) $(BUILD)/libfelix.a
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD)/felix-hex $(BUILD)/assiris: $(BUILD)/%: $(BUILD)/tools/%.o $(BUILD)/libfelix.a
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD)/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) -c -o $@ $<

$(BUILD)/tests/%.o: tests/%.cpp | $(MTP)
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $(MTP_FLAGS) $(CXXFLAGS) -c -o $@ $<

# µTest++ 6.0.1 calls fwrite() with a null pointer for an empty text, which
# stops the sanitized tests when they are compiled with GCC; Clang does not
# notice it. Only this verification is disabled, and only for its objects.
# https://github.com/micro-os-plus/micro-test-plus-xpack/issues/296
$(BUILD)/micro-test-plus/%.o: $(MTP)/src/%.cpp
	@mkdir -p $(@D)
	$(CXX) -std=c++20 $(MTP_FLAGS) $(CXXFLAGS) -fno-sanitize=nonnull-attribute -c -o $@ $<

$(MTP):
	@echo "µTest++ is not installed; run: xpm install"; exit 1

$(BUILD)/tools/%.o: tools/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $(CXXFLAGS) -c -o $@ $<

EXAMPLES = $(wildcard examples/*.hex examples/book/*.hex)
SOURCES = $(wildcard examples/*.asm examples/book/*.asm)

test: $(BUILD)/felix-tests
	$(BUILD)/felix-tests
	$(MAKE) examples

# The expected results are in the comments of each example. The exit code of
# felix-hex is not used, because some examples end with a trap. The words of
# the .hex files were not made with the assembler, so they verify it.
examples: $(BUILD)/felix-hex $(BUILD)/assiris
	@failed=0; \
	for example in $(EXAMPLES); do \
	  $(BUILD)/felix-hex $$example \
	    | awk -f tests/check-example.awk $$example - || failed=1; \
	done; \
	mkdir -p $(BUILD)/examples; \
	for source in $(SOURCES); do \
	  assembled=$(BUILD)/examples/$$(basename $$source .asm).hex; \
	  $(BUILD)/assiris -a -o $$assembled $$source \
	    && awk -f tests/compare-words.awk $${source%.asm}.hex $$assembled \
	    || failed=1; \
	done; \
	if [ $$failed -ne 0 ]; then echo "some examples failed"; exit 1; fi; \
	echo "$(words $(EXAMPLES)) examples, $(words $(SOURCES)) sources, 0 failed"

check:
	$(MAKE) BUILD=build/sanitize CXXFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all" test

clean:
	rm -rf build

.PHONY: all test examples check clean
-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
