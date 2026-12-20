CXX := clang++
CPPFLAGS := -Isrc -Itradingsystem
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic
HEADERS := $(wildcard src/*.hpp tradingsystem/*.hpp)
.PHONY: all test demo full clean sanitize
all: build/treasury
build/treasury: src/main.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@
build/unit_tests: tests/unit_tests.cpp src/main.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@
test: all build/unit_tests
	./build/unit_tests
	python3 tests/integration.py
demo: all
	python3 scripts/run.py --demo
full: all
	python3 scripts/run.py --count 1000000 --output output/full --data data/full
sanitize:
	$(MAKE) build/unit_tests CXXFLAGS='-std=c++20 -O1 -g -Wall -Wextra -fsanitize=address,undefined' -B
	./build/unit_tests
clean:
	python3 scripts/clean.py

.PHONY: ui
ui: all
	python3 scripts/dashboard.py
