# December 18 replay

The final make test full run passed both suites and both socket comparisons. The macOS time utility reported 101.01 seconds wall time including generation and tests, and a maximum resident set size of 581,517,312 bytes. The full launcher measured 88.156 seconds excluding input generation. These are local observations. The resident figure is the command measurement, not a sum of simultaneous process sizes.

The 100 logged GUI samples covered seven CUSIPs with a minimum interval of 300 ms. The evaluator checked all 1,166,669 hedge prices and paired inventory reductions. The full output stays local. Run make full and python3 scripts/evaluate.py output/full to reproduce the evidence.
