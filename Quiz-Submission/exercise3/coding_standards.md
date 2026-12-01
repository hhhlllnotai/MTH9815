# Coding standards

Use C++20 and compile with `-fno-exceptions -Wall -Wextra -Wpedantic -Werror`. Follow the course's Google-style conventions: explicit ownership, RAII, private class state, small functions, and self-contained headers. Do not delegate the required algorithms to an STL sort or heap adaptor. Standard containers may supply scratch/bucket storage; test-only standard algorithms provide independent oracles.

Generation instructions: implement the exercise's documented invariants and boundary behavior; avoid out-of-bounds access, dangling pointers, unsigned-loop underflow, and signed subtraction overflow. Use size_t for indices, use unsigned modular offsets for integral bucket ranges and scaled coordinates for floating ranges, and check heap size before incrementing. Allocate and initialize a new heap node before attaching it. Keep ownership unique and parent links non-owning. Avoid input/output in algorithm kernels except fatal contract diagnostics. Treat allocation failure as fatal in this no-exceptions build.

Constrain templates with the Numeric concept, preserve T throughout value storage and temporaries, and consistently use NumericLess rather than built-in floating comparisons when NaNs may appear. Keep index/size arithmetic separate from value arithmetic.
