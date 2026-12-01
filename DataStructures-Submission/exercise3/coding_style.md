# Coding style

Use two spaces for indentation, braces on the declaration/control line, and descriptive names. Types and functions use PascalCase; variables use snake_case; class data members end in an underscore. Use `.h` for template headers and `.cc` for executable sources. Use unique include guards, direct includes, `nullptr`, `override`, and explicit single-argument constructors. Keep declarations inside namespace `homework` and avoid `using namespace` in headers. Write comments for ownership, lifetime, and non-obvious guarantees rather than repeating code.

Prefer lines of about 80 characters. This file documents style instructions; it does not claim an automated style-linter pass. Required names such as `Hashtable`, `IndexOf`, and `ListIterator` follow the assignment spelling.
