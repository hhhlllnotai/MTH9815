# Makefile generation and compilation

Generate the root Makefile with all, test, run, sanitize, and clean targets. Compile examples/demo.cc and tests/quiz_test.cc as separate executables; include headers using -Iinclude, and list all headers as dependencies. Create build/ with an order-only prerequisite and use real tabs for recipe commands. Mark command targets phony. Permit a compiler override such as make CXX=clang++.

From this exercise directory:

```sh
make -C .. all
make -C .. test
make -C .. run
make -C .. sanitize
```

The test compilation is equivalent to:

```sh
c++ -I../include -std=c++20 -fno-exceptions \
  -Wall -Wextra -Wpedantic -Werror -O2 \
  ../tests/quiz_test.cc -o /tmp/quiz_tests
/tmp/quiz_tests
```

The sanitizer target adds address/undefined-behavior instrumentation, debug symbols, frame pointers, and -fno-sanitize-recover=all so findings stop execution. Do not compile header files as separate object files. Clean removes only generated build output. These commands require no third-party test library.
