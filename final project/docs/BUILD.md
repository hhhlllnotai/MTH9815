# Build and Makefile design

Use macOS with Xcode Command Line Tools, Python 3.9+ and Make. No third-party Python package is needed. From the project root run make clean followed by make -j2 all build/unit_tests. The outputs are build/treasury and build/unit_tests. Run make test to invoke both suites. make clean removes build products only.

To recreate the Makefile, set CXX to clang++, add -Isrc and -Itradingsystem to CPPFLAGS and use -std=c++20 -O2 -Wall -Wextra -Wpedantic. Make each executable depend on its source and both sets of headers. Create build/ before compiling. Use tab-indented recipes and automatic variables $< for the first prerequisite and $@ for the target. The test includes main.cpp with its entry point disabled. Compile each executable as one translation unit because starter headers contain non-inline definitions.

Declare command targets phony. Keep compilation separate from the demo, full, ui and test recipes. make sanitize forces a unit rebuild with AddressSanitizer and UndefinedBehaviorSanitizer. Rebuild normally with make -B test afterward.
