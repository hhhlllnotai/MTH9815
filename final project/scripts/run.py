#!/usr/bin/env python3
"""Launch four isolated C++ processes and verify transport reconciliation."""
import argparse
import json
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'build/treasury'


def run(count, data, output, port=24000, pause=0):
    data, output = Path(data).resolve(), Path(output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(BIN), 'generate', str(data), str(count)], check=True)
    processes, logs = [], []
    start = time.monotonic()
    try:
        commands = [
            ['sink-tcp', str(port + 4), str(output / 'execution_socket.txt')],
            ['sink-udp', str(port + 5), str(output / 'stream_socket.txt')],
            ['run', str(output), str(port)],
            ['feed', str(data), str(port), str(pause)],
        ]
        for name, command in zip(['execution_sink', 'stream_sink', 'system', 'feed'], commands):
            log = open(output / f'{name}.log', 'w')
            logs.append(log)
            processes.append(subprocess.Popen([str(BIN), *command], stdout=log, stderr=subprocess.STDOUT))
        # Feed completion implies every inbound batch was acknowledged.
        while any(p.poll() is None for p in processes):
            for process in processes:
                if process.poll() not in (None, 0):
                    raise RuntimeError(f'{process.args[1]} failed; see {output}')
            if time.monotonic() - start > 3600:
                raise TimeoutError('replay exceeded one hour')
            time.sleep(0.05)
        for process in processes:
            if process.wait():
                raise RuntimeError(f'{process.args[1]} failed; see {output}')
    finally:
        for process in processes:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
        for log in logs:
            log.close()
    summary = json.loads((output / 'summary.json').read_text())
    expected = 7 * ((count - 1) // 6 + 1)
    assert summary['updates'] == count * 7
    assert summary['executions'] == expected
    assert summary['execution_trades'] == expected
    assert summary['streams'] == count * 7
    assert summary['file_trades'] == 70 and summary['inquiries'] == 70
    assert summary['inquiry_transitions'] == 210
    # Binary comparison after timestamp stripping checks content and order.
    def compare(left, right):
        with open(output / left) as a, open(output / right) as b:
            from itertools import zip_longest
            n = 0
            for x, y in zip_longest(a, b):
                n += 1
                assert x is not None and y is not None, (left, right, 'count mismatch')
                assert x.split(',', 1)[1] == y.split(',', 1)[1], (left, right, 'content mismatch')
            assert n == (expected if left == 'executions.txt' else count*7)
    compare('executions.txt', 'execution_socket.txt')
    compare('streaming.txt', 'stream_socket.txt')
    summary['elapsed_seconds'] = round(time.monotonic() - start, 3)
    summary['socket_reconciliation'] = 'PASS'
    (output / 'validation.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(json.dumps(summary, indent=2))
    return summary


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--count', type=int, default=1200)
    parser.add_argument('--data', default='data/demo')
    parser.add_argument('--output', default='output/demo')
    parser.add_argument('--port', type=int, default=24000)
    parser.add_argument('--demo', action='store_true')
    args = parser.parse_args()
    run(args.count, ROOT / args.data, ROOT / args.output, args.port, 250 if args.demo else 0)
