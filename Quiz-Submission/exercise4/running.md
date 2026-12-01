# Exercise 4 standalone execution

From this directory run:

```sh
make -C .. run
```

Or, after building, invoke `../build/demo` directly. This is a standalone example rather than a test case; it requires no input files or arguments. It uses TimSort to sort prices, adds priorities to a linked max-heap, then removes them in descending order.

Expected output:

```text
Sorted prices: 99 99 101 103 105
Heap root: 10
Removal order: 10 10 5 3 1
Sorted fractional prices: 99.125 99.750 101.500
Floating heap maximum: 101.500
```

For a different algorithm, replace quiz::TimSort in ../examples/demo.cc with any of the other eight sort names and rebuild. For an Add-only demonstration, omit the removal loop and inspect Top/Root. The README shows how to call the API from another C++20 program.
