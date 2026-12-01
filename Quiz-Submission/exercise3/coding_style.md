# Coding style

Use two-space indentation, braces on the declaration/control line, PascalCase types/functions, snake_case variables, and trailing underscores for private class data members. Plain struct fields do not take trailing underscores. Use .h for reusable code and .cc for executable translation units. Keep include guards unique, include direct dependencies, put declarations in namespace quiz, and avoid using-namespace directives in headers. Keep source lines at most 80 columns.

Document the algorithm choices, comparison tie behavior, ownership, complexity assumptions, and invalid operations. Preserve required algorithm names. Define reusable functions inline in headers to avoid duplicate definitions when multiple translation units include them. Only the tests may use std::sort or std::priority_queue as oracles.
