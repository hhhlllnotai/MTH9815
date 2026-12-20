# Verification procedure

Run make test from a clean build. The unit executable checks all 256 fractional remainders, malformed prices, add versus update notifications, short inventory, risk segregation, an independent annuity calculation and tight-spread alternation. The integration suite uses 1,025 updates per security to include both price turning points. Expect 7,175 streams, 1,197 executions and 210 inquiry transitions. The socket comparison strips timestamps and checks every remaining field in order.

Design new cases by varying one input at a time. For example, split a TCP row between writes, duplicate a UDP packet, submit a duplicate trade ID or reverse a customer side. Specify the expected event count, side and price independently before coding the assertion. For timing use a monotonic clock and also check emitted timestamps. Fault injection and adverse network conditions are outside the recorded loopback checks.

Run make sanitize for instrumented unit tests. Run make full and then python3 scripts/evaluate.py output/full for strategy checks. Verify 7,000,000 streams, 1,166,669 hedge executions, 2,333,408 positions and four times as many risk rows. Inspect evidence/ for results. The manual covers the GUI and a 12-update walkthrough. A previous browser run verified seven rows, six recent executions and completion after 132 frames. The final logging revision is checked separately on the full replay.

The demo timer is independent of the number of ticks. A fast run can end before the second frame. The full data set should reach the cap of 100 GUI rows. The display keeps updating after that cap.
