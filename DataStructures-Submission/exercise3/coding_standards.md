# Coding standards

Compile as C++20 with `-Wall -Wextra -Wpedantic -Werror`. Use RAII to release owned memory, define template implementations in self-contained headers, and prevent shallow container copies by explicitly deleting copy/move operations. Store links as non-owning pointers where the containing list owns nodes; state ownership in comments. Check indices before dereferencing and allocate/copy before committing structural changes. Keep destruction iterative for long chains. Do not use an STL container as a substitute for the structure being implemented.

The assigned reference is the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html). Follow its naming, ownership, and readability conventions. The code disables exceptions with `-fno-exceptions` and keeps data members private. Invalid API use terminates with a diagnostic; element/policy operations must not throw. See `../SOLUTION_NOTES.md` for contracts and limitations.

Generation instruction: implement the exercise's documented contracts, preserve required signatures, avoid undefined behavior and dangling references, and compile and test the result, including fatal contracts in child processes. Make correctness and object lifetimes explicit before optimizing.
