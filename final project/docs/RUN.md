# Running outside the tests

Run make in the project root. Use a fresh destination to retain previous results. Each replay rewrites its named files.

    python3 scripts/run.py --count 12 --data data/manual --output output/manual
    python3 scripts/evaluate.py output/manual
    make full
    python3 scripts/evaluate.py output/full

Count is per security. Full mode needs several GB free and runs without artificial delays. The launcher generates data, starts both sinks, the dealer and the feed, and checks the exits and output records. Do not disable Python assertions. Inspect the four logs and validation.json in the selected output directory. An existing validation file may be stale after an interrupted rerun.

## Graphical demonstration

Run make ui and visit http://127.0.0.1:8080 using that exact address. Click Start replay. Watch all seven pricing mids, reference bids and offers, book exposure, net dollar PV01 and recent hedges. The display samples a completed seven-security group no more often than every 300 ms. The first 100 logged frames rotate across CUSIPs. The browser continues polling dashboard.csv through the server after the log fills. Replay again restarts the simulation. Wait for Complete and press Control-C in the server Terminal to stop. Closing the browser leaves the server running.

The UI uses output/dashboard and base port 26200. The automated test uses 26100. The default launcher uses 24000. In order from the base port, the channels are UDP prices, UDP books, TCP trades, TCP inquiries, TCP executions and UDP quotes. Choose a different base using --port on scripts/run.py if needed.

## Separate terminals

For a short replay, generate inputs and create the destination first.

    build/treasury generate data/separate 12
    mkdir -p output/separate

Start each following line in its own Terminal from the project root in order. The optional verbose argument prints every received row.

    build/treasury sink-tcp 25004 output/separate/execution_socket.txt verbose
    build/treasury sink-udp 25005 output/separate/stream_socket.txt verbose
    build/treasury run output/separate 25000
    build/treasury feed data/separate 25000 0

The final number is the delay in milliseconds per batch. The receivers exit at end of replay.
