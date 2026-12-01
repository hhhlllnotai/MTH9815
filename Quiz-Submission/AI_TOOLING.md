# Agentic AI tooling disclosure

OpenAI Codex was used in the local workspace to read the quiz instructions from the Word file's Office XML, design and implement the algorithms, write the required Markdown documentation and Makefile, and run the compiler, tests, demonstration, sanitizers, and static analysis. No subagents were used.

The supplied Data Structures I and II lecture decks and the earlier course homework establish the context for arrays, complete binary trees, heap insertion, root removal, ownership, and coding conventions. The original inputs remain unchanged. Sorting algorithms are implemented directly; `std::sort` is used only as an independent test oracle. The heap oracle is `std::priority_queue`, used only in tests.

Important generation decisions include three-way quicksort partitioning, recursion on the smaller partition to bound stack usage, a natural-run TimSort with invariant-controlled merging, a documented omission of TimSort galloping, integer-safe bucket indexing for negative/extreme values, and a linked complete max-heap addressed by one-based binary indices. Invalid empty-heap operations are verified in separate child processes.

The delivered six Markdown files per exercise document requirements and how to generate, build, test, and run the code. Actual command outcomes are recorded in `VALIDATION.md`; no student identity, group membership, instructor approval, or human review is asserted.

## Generic numeric extension

At the user's request, Codex templated all nine sorts and the linked heap, introduced a C++20 Numeric constraint and explicit NaN ordering, preserved container/span deduction, redesigned bucket indexing for wide integers and floating extrema, and added 18-type regression coverage. Examples, documentation, validation, and the ZIP were updated. The earlier DataStructures-Submission is outside this change.
