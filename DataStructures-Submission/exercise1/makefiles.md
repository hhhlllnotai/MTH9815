# Makefile generation and compilation

Generate a root Makefile with separate executable targets for `examples/demo.cc` and `tests/data_structures_test.cc`. Add all headers as dependencies so changing a template forces recompilation. Create `build/` using an order-only prerequisite. Mark all/test/run/sanitize/clean phony, use actual tabs for recipes, honor a command-line CXX override, and clean only generated build output.

From this exercise directory:

```sh
make -C .. all
make -C .. test
make -C .. sanitize
```

The compiler command is equivalent to:

```sh
c++ -I../include -std=c++20 -fno-exceptions -Wall -Wextra -Wpedantic -Werror -O2 \
  ../tests/data_structures_test.cc -o /tmp/data_structures_tests
/tmp/data_structures_tests
```

The root Makefile compiles template headers through the translation units that use them. Do not compile a `.h` as a separate object file. The sanitizer target uses AddressSanitizer, UndefinedBehaviorSanitizer, debug information, frame pointers, and `-fno-sanitize-recover=all` so sanitizer findings terminate execution. It requires compiler/platform sanitizer support. `make -C .. clean` removes generated binaries.
