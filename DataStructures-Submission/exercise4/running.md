# Exercise 4 standalone execution

From this directory:

```sh
make -C .. run
```

This builds and runs the independent demonstration in `../examples/demo.cc`; it is not a test case and executes all four structures. To run the compiled binary directly:

```sh
../build/demo
```

Exercise 1 prints a singly linked sequence of two securities. Exercise 2 removes a Treasury from a doubly linked list. Exercise 3 inserts and updates a Treasury price. Exercise 4 grows a vector to size/capacity 5/8 and then pops and shrinks it to 4/4. No input files or command-line arguments are needed. Include the appropriate self-contained header from `../include/` when using a structure in another program, and qualify its name with `homework::`.
