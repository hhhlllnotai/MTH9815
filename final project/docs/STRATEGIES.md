# Execution cost and inventory risk

Run python3 scripts/evaluate.py output/full after make full. The script reads every hedge and subsequent position change and fails if direction, price distance, size or the reducing trade differs from the generated replay. These results describe synthetic turnover.

## Crossing at the tightest spread

The market listener alternates directions per CUSIP only at a two-tick spread. A buy takes the offer and a sale hits the bid for 10 million face. Cost relative to the contemporaneous mid equals half the spread in ticks times face divided by 25,600. Each hedge costs $390.625.

For the same number and size of trades, a trader crossing at a uniformly random phase of the six-update cycle faces an expected five-tick spread. Expected cost per trade is $976.5625. Across 1,166,669 hedges, measured crossing cost is $455,730,078.13 versus a modeled $1,139,325,195.31. Waiting saves **60%** of expected spread cost. This comparison ignores market movement during the wait, latency, fees and impact. It measures a spread advantage only.

## Inventory-adjusted quotes

A long dealer lowers both prices by two ticks and a short dealer raises both by two ticks. Visible size is one million per side with two million hidden. After publication, the algorithm compares the reducing side to the external book and fills at its best price up to visible size, available liquidity and outstanding inventory.

Compare a dealer receiving the same hedges with a centered quote. With aligned mids and positive spreads, a centered quote never crosses. Its inventory alternates between 10 million and zero. The skewed dealer sells one million after the first purchase and buys one million after the next sale. Its corresponding positions are nine million and zero. The evaluator weights each post-update position by the number of updates until the next hedge, including the final partial cycle.

| Full replay measure | Centered | Skewed |
|---|---:|---:|
| RMS face per instrument | $7,071,082 | $6,363,974 |
| Peak absolute post-update face | $10,000,000 | $9,000,000 |
| Extra spread cost | $0 | $45,573,007.81 |

The skew cuts RMS inventory by 10% and mean squared exposure by 19%. It trades 1,166,669 times at the submitted limit, giving zero price improvement. A dealer benefits economically only if avoided inventory costs and other benefits exceed the extra crossing costs. No positive net trading alpha is established by these fills. The simulator assumes immediate liquidity and does not model customer demand. The two strategy benchmarks measure different effects and should not be added as realized profit.
