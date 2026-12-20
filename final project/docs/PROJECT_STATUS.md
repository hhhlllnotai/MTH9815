# Treasury dealer simulation

MTH 9815   /   Project status and component guide   /   December 18, 2026

The dealer processed **7 million paired price and order book updates** across seven Treasury issues. Both receivers matched every published record to local history in order. The full run took 88.156 seconds after data generation.

## What happens during a replay

1. The generator writes four synthetic input files. A separate feed process sends initial trades to the dealer, then market updates, then customer inquiries.
2. The dealer updates inventory from trades. For each paired update, it processes the book first, so a hedge changes the inventory used to calculate the next dealer quote.
3. Two external receivers record executions and quotes. The dealer independently writes histories, risk and dashboard snapshots. The launcher compares both pairs of files after the processes exit.

## Verified results

| Full replay | Observed | Meaning |
|:----------------------|-------------:|:--------------------------------|
| Price streams | 7,000,000 | One dealer quote per input price |
| Hedge executions | 1,166,669 | Tight spreads only |
| Streaming fills | 1,166,669 | Reductions booked separately |
| Position records | 2,333,408 | Both fill types plus 70 initial trades |
| Risk records | 9,333,632 | Four rows per position |
| Inquiry records | 210 | Three states per request |
| GUI log | 100 | All seven bonds, 300 ms minimum gap |

The hedge rule reduced expected spread costs by 60% against a uniform timing benchmark. Quote skew reduced root mean square inventory by 10% at an additional crossing cost. The replay does not establish positive net trading profit.

## Where to look

Pages 2–4 cover source ownership, the twelve services and network connections. Pages 5–7 trace a trade, explain valuation and map the output files. Pages 8–9 cover strategy results, tests and operation. Four landscape diagrams follow.

\newpage

# Source files and design

The Makefile builds one C++20 executable, build/treasury. Its command-line mode determines its role. The services share the dealer's address space. Only the feed, dealer and two receivers communicate over the six trading sockets.

## C++ implementation

**src/main.cpp** dispatches generate, feed, run, sink-tcp and sink-udp. Generate writes the files. Feed sends their rows. Run constructs objects, registers listeners and controls event order. Sink prints a preview and saves every received record. ParsePrice, ParseBook, ParseTrade and ParseInquiry turn text into typed objects.

**src/common.hpp** provides the security registry, auction yields, valuation, sequence patterns, price conversion, timestamps and input checks. Store caches values in a hash map. Listener adapts add and update callbacks to functions registered in Run. A copy of each event keeps nested inquiry transitions from overwriting the event being delivered.

**src/network.hpp** owns socket descriptors and implements file readers, TCP framing, acknowledged UDP batches, inbound parsing adapters and outbound publishing. See page 4 for the path across each process boundary.

**src/services.hpp** contains the concrete dealer services, algorithm wrappers, inquiry response connector, sector definitions, serializers and historical file writers. Page 3 maps each service to its state and outputs.

## Supplied interfaces and data models

The tradingsystem directory preserves the course design. In soa.hpp, Service defines keyed access and notification, ServiceListener receives events and Connector publishes data. products.hpp represents Product, Bond and IRSwap. This replay uses Bond. The service headers define Price, OrderBook, Trade, Position, PV01, ExecutionOrder, PriceStream, Inquiry and their base interfaces.

Repairs include virtual declarations and destructors, public historical inheritance, missing getters, position aggregation and safe default product initialization. Price owns its product so cached values can be assigned safely. date.hpp replaces the Boost dependency with a C++20 calendar wrapper.

## Connection to the lectures

The SOA lecture motivates keyed services and observers. The distributed systems lecture informs process separation. The data structures lectures inform the hash tables, sorted depth maps and bounded deque of six recent executions. The replay is synchronous within the dealer, so listener registration order matters.

\newpage

# The twelve services

Unless specified otherwise, each service caches its latest object by CUSIP. The names below match the classes in src/services.hpp. Run in src/main.cpp connects them.

## Market inputs and hedge execution

**1. BondMarketDataService** stores OrderBook snapshots. GetBestBidOffer selects the highest bid and lowest offer. AggregateDepth combines quantities at equal prices in sorted order. The hedge algorithm expects best levels first in the generated rows.

**2. BondAlgoExecutionService** listens to books. At a two-tick spread it alternates direction per bond. AlgoExecution holds a shared reference to the resulting order.

**3. BondExecutionService** receives ExecuteOrder for BROKERTEC, notifies history and booking listeners, then publishes the execution over TCP. The simulator assumes a fill at displayed size without waiting for exchange confirmation.

## Pricing and customer quotes

**4. BondPricingService** stores the mid and spread. It drives streaming and the display and provides the most recent reference quote for inquiries.

**5. BondAlgoStreamingService** reads position and best market prices, shifts the center, and wraps the two-sided PriceStream in AlgoStream. A marketable reducing quote can trigger a direct booking callback after publication.

**6. BondStreamingService** receives PublishPrice, notifies history and sends the quote through its UDP publisher. Publishing a quote by itself creates no trade.

**7. BondInquiryService** keys requests by inquiry ID. Its quote listener and InquiryQuoteConnector complete the customer lifecycle described on page 5.

## Accounting and reporting

**8. BondTradeBookingService** rejects duplicate trade IDs. File trades, execution trades and streaming fills all enter the same position listener.

**9. BondPositionService** applies signed face by book through AddTrade, then publishes the resulting position to history and risk.

**10. BondRiskService** converts aggregate positions to signed PV01 and supplies sector totals through GetBucketedRisk.

**11. GUIService** caches prices and throttles display events after all seven bonds have updated. The file cap applies only to the log.

**12. BondHistoricalDataService** has five typed instances. PersistData delegates each event to its file connector. The files retain the event sequence.

\newpage

# Feed generation and network transport

The generator writes headerless CSV text under data/. Its count argument is per bond. The full configuration uses one million iterations across all seven bonds.

## Four input files

**trades.txt** contains ID, CUSIP, price, book, quantity and dealer side. Ten trades per security alternate BUY at 99 and SELL at 100. Sizes cycle from one to five million and books rotate through TRSY1, TRSY2 and TRSY3.

**prices.txt** contains sequence, CUSIP, mid and spread. The mid starts at 99, rises one tick per step to 101 and reverses. A full cycle takes 1,024 steps. Pricing spreads alternate two and four ticks.

**marketdata.txt** contains sequence and CUSIP followed by five groups of bid, bid size, offer and offer size. Sizes increase from 10 to 50 million. Each deeper price moves one tick outward. The top spread repeats 2, 4, 6, 8, 6, 4 ticks. The two spread requirements differ, so the feeds always agree on mid while spreads can differ.

**inquiries.txt** contains ID, CUSIP, customer side, quantity, initial zero price and RECEIVED state. The feed sends ten per security after all price updates.

## The six localhost channels

| Port | Protocol | Data and destination |
|:-----|:---------|:---------------------------------------------|
| 24000 | UDP | Prices to the dealer's paired input |
| 24001 | UDP | Order books to the paired input |
| 24002 | TCP | Trades to booking |
| 24003 | TCP | Customer requests to inquiry processing |
| 24004 | TCP | Executions to the execution receiver |
| 24005 | UDP | Quotes to the stream receiver |

The integration and dashboard modes use the same offsets from 26100 and 26200. Browser HTTP uses port 8080 separately.

FileFeedConnector reads lines. TcpTextConnector sends newline-delimited records and TcpReader buffers partial reads. UdpTextConnector sends up to 32 input rows per batch. SocketPublisher batches up to 64 outgoing quotes. UdpSender waits for acknowledgements and retries. UdpReceiver suppresses duplicate batches. Run checks sequence, CUSIP and mid before InboundConnector calls OnMessage. Normal local delivery passed. Loss and failure recovery were not stress-tested.

\newpage

# One bond through the dealer

Use the 2-year Treasury, CUSIP **91282CPL9**, to trace the first twelve updates. For a price written as 100-25+, add 25/32 and 4/256 to 100. A plus sign means four ticks. One tick equals 1/256 of a price point per $100 face.

## Inventory before the first market update

The ten initial trades leave TRSY1 at negative $6 million, TRSY2 flat and TRSY3 at positive $6 million. Total inventory is zero. The first price and book both have a mid of 99-000. The best market bid is 98-317 and the offer is 99-001.

| Event | Dealer decision | Net face |
|:-----------------|:-------------------------------------|---------:|
| Sequence 0 book | Buy $10 million at 99-001 | +$10m |
| Sequence 0 price | Sell $1 million at 98-317 | +$9m |
| Sequences 1–5 | No further fills | +$9m |
| Sequence 6 book | Sell $10 million at 99-005 | −$1m |
| Sequence 6 price | Buy $1 million at 99-007 | $0 |

The first hedge lifts the offer. The dealer is now long, so it lowers its quote center two ticks. Its resulting bid of 98-315 and offer of 98-317 appear in streaming.txt. The offer meets the market bid. This triggers the smaller sale. The execution listener rotates hedge trades across the three books. The streaming callback uses its own book counter.

## Three prices serve different purposes

The dashboard shows the reference mid and its bid and offer. The external order book determines where the dealer can trade. The streamed quote includes the inventory adjustment. Comparing these values as though they must match would misdiagnose a valid replay.

## Inquiry lifecycle

The first request for this bond in the 12-update run is a customer BUY. The final mid is 99-013 and the pricing spread is four ticks. The listener quotes 99-015 for a buy and 99-011 for a sell. The quote connector reenters OnMessage twice. History runs first so the file shows RECEIVED, QUOTED and DONE in order. DONE preserves the price. Completing a simulated inquiry does not change inventory.

\newpage

# Securities and interest-rate risk

The registry in src/common.hpp fixes the valuation date at December 1, 2025. Each T security uses its November 2025 auction high yield. The linked tenors open the corresponding Treasury auction releases. Tenors describe original issue terms.

| Tenor | CUSIP | Coupon | Maturity | Yield |
|:------|:-----------|--------:|:-----------|-------:|
| [2Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251124_3.pdf) | 91282CPL9 | 3.375% | 2027-11-30 | 3.489% |
| [3Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251110_4.pdf) | 91282CPK1 | 3.500% | 2028-11-15 | 3.579% |
| [5Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251125_4.pdf) | 91282CPN5 | 3.500% | 2030-11-30 | 3.562% |
| [7Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251126_3.pdf) | 91282CPM7 | 3.750% | 2032-11-30 | 3.781% |
| [10Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251112_2.pdf) | 91282CPJ4 | 4.000% | 2035-11-15 | 4.074% |
| [20Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251119_2.pdf) | 912810UQ9 | 4.625% | 2045-11-15 | 4.706% |
| [30Y](https://www.treasurydirect.gov/instit/annceresult/press/preanre/2025/R_20251113_3.pdf) | 912810UP1 | 4.625% | 2055-11-15 | 4.694% |

## From coupon payments to dollar PV01

DirtyPrice works backward from maturity in semiannual coupon periods. It respects month-end dates and discounts the first remaining period using the fraction of actual days left. The final cash flow includes principal. All prices in the formula are per $100 face.

Unit PV01 equals the dirty price at yield minus one basis point less the dirty price at yield plus one basis point, divided by 200. The factor of two centers the difference and the factor of 100 converts it to one dollar of face. Multiplying by signed face gives dollars per basis point.

For the first two-year trade the unit value is about 0.00019105553. A long $1 million position has **+$191.06 per basis point** under the reported convention. A one-basis-point rise therefore implies an approximate $191.06 loss. A short position reverses the sign.

## How to reconcile sector totals

FrontEnd combines 2Y and 3Y. Belly combines 5Y, 7Y and 10Y. LongEnd combines 20Y and 30Y. The risk listener records the changed security and sums the latest signed exposures of each bucket. A missing position contributes zero. After the first trade, FrontEnd alone has exposure.

These are fixed-yield sensitivities. The risk service responds to position changes and does not recalibrate yields as simulated mid prices move. The independent unit test checks the 2Y value against an annuity calculation.

\newpage

# Files, dashboard and controls

Each run writes inside its own output directory. HistoricalFileConnector prefixes a UTC timestamp with millisecond precision. Serialize formats Treasury prices fractionally. The fields below follow the timestamp.

## Five historical records

**positions.txt** contains CUSIP, signed quantities in TRSY1 through TRSY3 and aggregate face. The three books must sum to the aggregate on every row.

**risk.txt** contains CUSIP, unit PV01, face and dollar PV01. The next three rows contain each sector name and its USD_PER_BP value.

**executions.txt** contains CUSIP, hedge ID, side, crossed price and visible quantity. The TCP receiver saves execution_socket.txt. Streaming fills enter position history directly and have no hedge execution row.

**streaming.txt** contains CUSIP, bid, offer and visible and hidden sizes for each side. The UDP receiver saves stream_socket.txt. Each receiver prints the first ten rows by default. The verbose option prints all rows.

**allinquiries.txt** contains inquiry ID, CUSIP, customer side, quantity, price and state. Each ID appears three times in the generated workflow.

## Start and stop the browser display

Run **make ui** in the project directory and open [the local dashboard](http://127.0.0.1:8080) at http://127.0.0.1:8080. Click Start replay. After Complete, choose Replay again or press Control-C in the server Terminal. Closing the tab leaves the server running.

The pricing listener updates the cache for every bond. The final bond in each group triggers a monotonic 300 ms throttle check. The first 100 accepted frames each log one rotating CUSIP in gui.txt. A separate listener writes dashboard.tmp and renames it to dashboard.csv so readers see complete snapshots.

The snapshot contains a frame number, timestamp and cumulative hedge count, followed by seven rows of prices, spread ticks, face and risk, then up to six recent hedges. scripts/dashboard.py serves web/index.html, starts a replay on POST /start and serves status and data on GET /state. The browser polls every 150 ms and redraws changed frames. It sums PV01 and flashes rising or falling mids.

The Chrome check observed 132 frames in about 43 seconds. The later full replay confirmed all seven log identifiers and a minimum recorded interval of 300 ms.

\newpage

# Strategy results and limitations

## What the hedge rule saves

The dealer alternates buying at the offer and selling at the bid for each CUSIP. It crosses only a two-tick spread. The immediate cost relative to mid is one tick times $10 million face divided by 25,600, or $390.625 per hedge.

A benchmark with equal size and trade count crosses at a uniformly selected phase of the six-step spread cycle. The mean spread is five ticks. Expected cost per trade is $976.5625. The two strategies therefore differ by $585.9375 per hedge.

| Full replay comparison | Amount |
|:------------------------------------------|------------------:|
| Expected cost at uniform timing | $1,139,325,195.31 |
| Observed hedge cost relative to mid | $455,730,078.13 |
| Modeled saving before other costs | $683,595,117.19 |
| Reduction in expected spread cost | 60% |

This isolates the half-spread paid on 1,166,669 hedges. The benchmark excludes changes in mid while waiting, fees, market impact and execution uncertainty. Large dollar totals reflect repeated synthetic turnover.

## What the streaming rule costs

The dealer lowers both quote prices by two ticks when long and raises them by two ticks when short. Each side displays $1 million and hides $2 million. A reducing fill is limited by visible size, inventory and available top-level liquidity.

With the same hedge sequence, centered quotes never cross the aligned market. The unadjusted dealer alternates between $10 million and zero. The skewed dealer alternates between $9 million and zero after each paired update. The evaluator weights each position by its duration in updates, including the final partial cycle.

| Exposure or cost | Centered | Skewed |
|:------------------------------|-------------:|-------------:|
| RMS face per instrument | $7,071,082 | $6,363,974 |
| Additional spread cost | $0 | $45,573,007.81 |

The skew reduced RMS inventory by **10%**. All 1,166,669 streaming fills occurred at the submitted limit, so measured price improvement was zero. To establish positive net alpha, the value of avoided inventory risk would have to outweigh trading costs. The simulation provides no estimate of that value.

\newpage

# Reproduction and test evidence

## Build and run from the project root

Use macOS, Clang with C++20 support, Make and Python 3.9 or later. Keep Python assertions enabled. The launcher needs permission to bind localhost ports.

    make
    make test
    python3 scripts/run.py --count 12 --data data/manual --output output/manual
    make full
    python3 scripts/evaluate.py output/full

The Makefile builds build/treasury and build/unit_tests. Each executable uses one translation unit because supplied headers define functions. The sanitize target runs instrumented unit tests. The demo target runs a paced file replay. The clean target invokes scripts/clean.py to remove build products only.

## What the checks establish

**Unit tests.** tests/unit_tests.cpp checks all tick remainders, invalid prices, add and update callbacks, short exposure, sector isolation, annuity PV01 and hedge rules. The instrumented unit run passed.

**Integration.** tests/integration.py follows one complete 1,025-update cycle per bond. It checks 7,175 streams, 1,197 hedges, position arithmetic, risk rows and quote transitions. scripts/run.py checks process exits, expected counts and every output socket row against its history, ignoring timestamps.

**Full run.** The timed test and full replay took 101.01 seconds including generation. The command reported 581,517,312 bytes maximum resident set size. This figure does not sum simultaneous process usage. scripts/evaluate.py independently replays the hedge and position records to produce the comparisons on page 8.

## Evidence and project documentation

The evidence folder contains RESULTS.md, both validation summaries, full-strategy.json and full-gui.txt. The dealer writes summary.json. The launcher writes validation.json after checks pass. Replaying replaces files at the same destination. For failures inspect the system, feed and receiver logs.

README.md links the build, run, testing, strategy, requirements and coding guides. AI_TOOLING.md records how Codex assisted development. The [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) informed new code. scripts/build_flowcharts.py generates docs/FLOWCHARTS.tex for the following diagrams. Optional live-market feeds and database storage are outside this implementation.
