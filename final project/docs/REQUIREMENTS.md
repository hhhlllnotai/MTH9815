# Requirements and design

The replay uses a fixed historical universe of seven November 2025 Treasury issues with ticker T. See the project report for CUSIPs, auction links and assumptions. Generate one million prices and books per bond, ten initial trades and ten customer inquiries per bond.

## Processing order

1. Generate four headerless CSV files. The feed reads each through FileFeedConnector. Trades arrive over TCP before market updates. Initial trades alternate BUY at 99 and SELL at 100, cycle through 1 to 5 million face and rotate TRSY1 through TRSY3.
2. Two UDP channels carry prices and five-level books. Sequence numbers, acknowledgements and retries protect the local replay. Run checks paired CUSIPs, sequence and mid, then dispatches the book before its price. The mid moves one tick per update from 99 to 101 and back. Pricing spreads alternate 2 and 4 ticks. Book spreads follow 2, 4, 6, 8, 6, 4 ticks. The assignment gives different ranges, so only mids always agree. Depth moves one tick outward on each side per level with 10 through 50 million face.
3. Market data triggers hedge execution. Pricing triggers streaming and the throttled display. Execution listeners book trades across three books. Streaming uses current inventory and the external book to generate reducing fills. Both paths update positions and then risk via listeners. See STRATEGIES.md.
4. Inquiries arrive over TCP after the last price. The history listener runs before the quote listener. The connector returns QUOTED and DONE synchronously using the pricing offer for customer buys and bid for sells. These state changes do not book trades.
5. Typed history connectors write positions, risk, executions, streaming and allinquiries text files with UTC millisecond timestamps. Positions include all books and aggregate. Risk includes the updated security and all three buckets. Prices use 32nds plus eighths of a 32nd. A plus sign denotes four ticks.
6. TCP execution and UDP stream receivers print a preview and save every row. The launcher compares both outputs in order, excluding independently recorded timestamps.

## Lecture connections

The SOA lecture motivates CUSIP-keyed last-value caches and observer callbacks. Trade and inquiry IDs retain distinct events. The data structures lectures inform the hash lookups, sorted depth maps and bounded recent-execution deque. The distributed systems lecture motivates separate network processes and ordered in-process dispatch. Transport is IPv4 loopback only.

The starter headers retain the base classes. Repairs cover pure virtual declarations, destructors, historical inheritance, missing accessors and position aggregation. Price owns its product for safe caching. A C++20 date wrapper replaces Boost. Live feeds and database persistence are optional extensions outside this implementation.
