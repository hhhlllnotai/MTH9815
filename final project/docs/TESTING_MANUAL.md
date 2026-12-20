# Testing the Treasury trading system

**MTH 9815  /  macOS Terminal  /  December 18, 2026**

**For the browser dashboard, go directly to page 5.**

Start with a small replay. Follow the 2-year Treasury through the dealer's books, then compare the records sent over the network with the history saved locally.

## 1. Build and run the automated tests

You need Clang with C++20 support, Make, Python 3 and permission to use localhost sockets. Open Terminal and run each line in order.

    cd "/Users/haoli/Workspace/Baruch/MTH9815/final project"
    make
    make test

An up-to-date build may print “Nothing to be done.” Look for both **Unit tests passed** and **Integration tests passed**. The integration test runs 1,025 updates per security, covering a complete price cycle from 99 to 101 and back. Its results are in output/integration.

## 2. Run the 12-update example

    python3 scripts/run.py --count 12 --data data/manual --output output/manual
    cat output/manual/validation.json
    wc -l output/manual/*.txt

The launcher generates inputs and starts four processes. It reuses the named folders, so choose different paths if you want to preserve a previous run. Keep Terminal in the project directory for all remaining steps.

## 3. Compare with the verified replay

| Record | Count | How to check it |
|:------------------------|--------:|:----------------------------------------|
| Prices and books | 84 each | 12 updates for each of 7 securities |
| Hedge executions | 14 | Two tight spreads per security |
| Dealer quotes | 84 | One quote per price |
| Position updates | 98 | 70 input trades + 14 hedges + 14 fills |
| Risk rows | 392 | Four rows per position update |
| Inquiry states | 210 | Three states for each of 70 inquiries |

Look for **socket_reconciliation** equal to **PASS**. This checks outgoing records against history. The next two pages explain how to check the financial logic separately.

\newpage

# Trace one Treasury through the market

Follow CUSIP **91282CPL9**. The feed sends trades first, then paired books and prices, then customer inquiries. Each bond's price sequence starts at zero.

## 4. Read the market inputs

    grep 91282CPL9 data/manual/prices.txt
    grep 91282CPL9 data/manual/marketdata.txt | head -1

A price row contains sequence, CUSIP, mid and full spread. The first row ends in **99-000,0-002**. A book row starts with sequence and CUSIP, followed by five groups of bid price, bid size, offer price and offer size.

In 99-xyz, add xy/32 and z/256 to 99. A plus sign in the final digit means four ticks. One tick is 1/256 of a price point.

| First book | Bid | Offer | Size per side |
|:-----------|------:|------:|--------------:|
| Level 1 | 98-317 | 99-001 | 10 million |
| Level 2 | 98-316 | 99-002 | 20 million |
| Level 3 | 98-315 | 99-003 | 30 million |
| Level 4 | 98-31+ | 99-00+ | 40 million |
| Level 5 | 98-313 | 99-005 | 50 million |

The best bid is one tick below 99 and the offer one tick above. Their midpoint must equal the price feed's mid. The book spread cycles through **2, 4, 6, 8, 6 and 4 ticks**. The pricing spread alternates between 2 and 4 ticks.

## 5. Check the executions and dealer quotes

    grep 91282CPL9 output/manual/executions.txt
    grep 91282CPL9 output/manual/streaming.txt | head -2

At sequence 0, expect order **H1** to buy 10 million at the offer of **99-001**. At sequence 6, **H8** sells 10 million at the bid of **99-005**. The other six bonds account for the intervening order IDs. No hedge should occur at a wider spread.

The dealer processes the book before the price. Its first purchase makes it long, so it moves the quote center down two ticks. The first streamed bid and offer are **98-315 and 98-317**. Each side shows 1 million visible and 2 million hidden. The offer meets the external bid, triggering a 1 million sale.

\newpage

# Reconcile inventory, risk and inquiries

## 6. Rebuild the position from signed trades

    grep 91282CPL9 data/manual/trades.txt
    grep 91282CPL9 output/manual/positions.txt

Add purchases and subtract sales. The first ten position rows for this bond come from the input trades. Check the running totals below in millions of face value.

    Trade number    1   2   3   4   5   6   7   8   9  10
    Signed size    +1  -2  +3  -4  +5  -1  +2  -3  +4  -5
    Aggregate      +1  -1  +2  -2  +3  +2  +4  +1  +5   0

After trade 10, TRSY1 holds −6 million, TRSY2 is flat and TRSY3 holds +6 million. Their sum is zero. The last four aggregate positions should be **+10, +9, −1 and 0 million**. Each hedge is followed by a smaller trade that reduces inventory. Only the two hedges appear in the execution log.

## 7. Match each position to four risk rows

    head -8 output/manual/risk.txt

The security row gives the timestamp, CUSIP, unit PV01, signed face value and dollar PV01. Multiply the first unit risk of about 0.00019105553 by 1,000,000. Expect **+$191.06 per basis point**. The second position reverses the sign.

Each security row is followed by three bucket totals. FrontEnd includes 2Y and 3Y, Belly includes 5Y, 7Y and 10Y, and LongEnd includes 20Y and 30Y. For the first trade only FrontEnd has exposure. Later, compare each bucket with the sum of its members' latest signed risks.

## 8. Follow a customer's quote request

    head -6 output/manual/allinquiries.txt
    grep 91282CPL9 data/manual/prices.txt | tail -1

Each inquiry ID appears in three consecutive rows. RECEIVED starts at 0-000. QUOTED sets the price and DONE retains it. The last mid is 99-013 with a four-tick spread. The customer buys at **99-015** and sells at **99-011**.

The inquiry service uses the latest pricing feed independently of the inventory adjustment in streamed quotes. Completing an inquiry does not book another trade in this implementation.

\newpage

# Verify transport and live updates

## 9. Compare both receivers with local history

The feed sends prices and books over UDP and trades and inquiries over TCP. The dealer publishes executions over TCP and quotes over UDP to separate receivers. Run these commands in zsh to exclude the independently generated timestamps.

    d=output/manual
    diff <(cut -d, -f2- "$d/executions.txt") <(cut -d, -f2- "$d/execution_socket.txt")
    diff <(cut -d, -f2- "$d/streaming.txt") <(cut -d, -f2- "$d/stream_socket.txt")

Both comparisons should be silent with no errors. If they print differences, compare the first mismatched ID or quote. Expect 14 rows in each execution file and 84 in each stream file.

## 10. Watch the throttled price file

Run **make demo** in the first Terminal. Open a second Terminal, repeat the directory command on page 1 and run the following once the file appears.

    tail -f output/demo/gui.txt

Press Control-C in the second Terminal to stop watching. After the demo ends, run:

    wc -l output/demo/gui.txt

Expect 100 rows at least 300 ms apart. The short replay produced one row because it finished in under 300 ms. For the interactive dashboard, see page 5.

## 11. Scale up after the small checks pass

    df -h .
    make full
    cat output/full/validation.json

Allow several gigabytes of free space. The full run targets 7 million paired updates, 7 million streams and 1,166,669 executions. The full replay matched these counts and passed socket reconciliation.

## If a check fails

**Socket errors.** Run the command below. For a port conflict, append `--port 25000` to the small replay command. For a permission error, use a Terminal that permits localhost sockets. The default replay uses ports 24000 through 24005.

    cat output/manual/*.log

**Strategy results.** The small replay reported zero streaming price improvement. Successful delivery and lower inventory alone do not establish profitability.


\newpage

# Start and stop the dashboard

## 1. Start the local server

Open Terminal on your Mac and run both lines. Leave this window open while you use the dashboard.

    cd "/Users/haoli/Workspace/Baruch/MTH9815/final project"
    make ui

When Terminal prints the address, open [http://127.0.0.1:8080](http://127.0.0.1:8080) in your browser. Use this exact address so the server accepts the replay request. If the dashboard is already running, open the link directly.

## 2. Start a replay

Click **Start replay**. The status changes to **Running**. Watch the seven Treasury rows, the display counter, positions, net PV01 and recent hedge executions. Green and red flashes indicate rising and falling mid prices.

The replay ends automatically after about 43 seconds. **Complete** means the launcher finished its checks. The last snapshot stays visible. Click **Replay again** to repeat the run. Each replay replaces the previous files in output/dashboard.

## 3. Stop the server

Wait for **Complete** if you want a finished set of results. Return to the Terminal window running **make ui** and press **Control-C** once. Wait for the shell prompt to return. You can then close the browser tab. To restart, run **make ui** again and refresh the page.

Closing the tab alone leaves the server running. There is no separate stop button for an active replay. Interrupting it may leave incomplete results.

## 4. Check the results

From the project folder, run these commands after the replay completes.

    wc -l output/dashboard/gui.txt
    cat output/dashboard/validation.json

The verified run showed 132 display updates, 8,400 streams and 1,400 executions. The display count can vary with timing. The log stops at 100 rows and rotates through all seven securities at the end of each seven-bond update. The screen continues updating all seven bonds.

**Address already in use?** Try the link first. If an earlier dashboard is open, reuse it or stop it in its original Terminal before starting another copy.
