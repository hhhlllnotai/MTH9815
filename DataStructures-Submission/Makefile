CXX = c++
CPPFLAGS = -Iinclude
CXXFLAGS = -std=c++20 -fno-exceptions -Wall -Wextra -Wpedantic -Werror -O2
BUILD = build
HEADERS = $(wildcard include/*.h)

.PHONY: all test run sanitize clean
all: $(BUILD)/demo $(BUILD)/tests

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/demo: examples/demo.cc $(HEADERS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

$(BUILD)/tests: tests/data_structures_test.cc $(HEADERS) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

test: $(BUILD)/tests
	./$(BUILD)/tests

run: $(BUILD)/demo
	./$(BUILD)/demo

sanitize: | $(BUILD)
	$(CXX) $(CPPFLAGS) -std=c++20 -fno-exceptions -Wall -Wextra -Wpedantic -Werror \
	  -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
	  -fno-omit-frame-pointer tests/data_structures_test.cc -o $(BUILD)/tests_sanitized
	./$(BUILD)/tests_sanitized

clean:
	rm -rf $(BUILD)
