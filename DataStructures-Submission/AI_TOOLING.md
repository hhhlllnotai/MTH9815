# Agentic AI tooling disclosure

This submission was developed with OpenAI Codex in a local workspace. Codex read both PowerPoint decks and the homework document by extracting their Office XML, consulted the assigned Google C++ Style Guide, revised error handling to comply with its no-exceptions policy, designed the implementations, wrote source and documentation, and executed the compiler, demonstration, and tests through shell tools. No subagents were used.

The presentation and document skills were consulted for reading the supplied files. The deliverables requested inside the assignment are Markdown documentation, C++ source, and build/test instructions. The original Word assignment is retained unchanged.

The tool actions and design decisions are represented by the delivered source, documentation, and validation record. These Markdown files are the documentation requested by the assignment, rather than a claim that an external prompt history is included. No group names, student identities, instructor approvals, or human review are asserted.

## Inputs

- `../DataStructures-Homework.docx`: exercise classes, exact list signatures, and submission requirements.
- `../Data Structures I.pptx`: slides 18–25 motivate contiguous storage, singly/doubly linked lists, cache locality, and separate chaining.
- `../Data Structures II.pptx`: slides 4–7 and 29 motivate geometric capacity growth, time/space tradeoffs, and memory layout.
- Google C++ Style Guide: https://google.github.io/styleguide/cppguide.html (consulted during development and the pre-submission audit).

## Design choices made during generation

- Retain the most recently removed node to satisfy the prescribed `T& Remove(int)` signature safely.
- Share forward iteration between singly and doubly linked lists, with virtual dispatch preserving doubly linked node invariants through a base reference.
- Use owned polymorphic hash/equality policies and precompute rehash destinations before modifying chains.
- Treat invalid API operations as fatal contracts; verify these with subprocess death tests and compile with -fno-exceptions.
- Double vector capacity, expose reserve/shrink operations, and construct only live elements.
- Test against STL reference containers with fixed random seeds and run memory/undefined-behavior instrumentation.

## Pre-submission audit on November 23 2026

Codex rechecked every class and method against the assignment, read the delivered documentation, rebuilt from clean source, and ran the tests, sanitizers, independent-header compilation, and Clang static analysis. The audit found and fixed eager instantiation of list equality through virtual IndexOf; IndexOf is now nonvirtual. It also corrected the nearer-end selection boundary, organized includes and formatting, added generic-element and object-lifetime regressions, and made sanitizer errors fatal. The final ZIP was rebuilt from the source tree and checked after extraction. No subagents were used for this audit.
