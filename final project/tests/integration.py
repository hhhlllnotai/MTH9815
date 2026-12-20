"""Replay one complete price cycle including both endpoints."""
import csv
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'scripts'))
from run import run

out = root / 'output/integration'
data = root / 'data/integration'
summary = run(1025, data, out, port=26100)


def rows(name):
    return list(csv.reader((out / name).read_text().splitlines()))


def ticks(s):
    whole, frac = s.split('-')
    return int(whole)*256 + int(frac[:2])*8 + int(frac[2].replace('+', '4'))


streams = rows('streaming.txt')
assert len(streams) == 7175
for _, cusip, bid, ask, bv, bh, av, ah in streams:
    assert ticks(bid) < ticks(ask)
    assert int(bh) == 2*int(bv) and int(ah) == 2*int(av)
orders = rows('executions.txt')
assert len(orders) == 1197
for i, (_, cusip, oid, side, price, size) in enumerate(orders):
    step = (i//7)*6
    mid = 101*256 - abs(512-step)
    buy = i//7 % 2 == 0
    assert side == ('BUY' if buy else 'SELL')
    assert ticks(price) == mid + (1 if buy else -1)
    assert int(size) == 10000000
positions = rows('positions.txt')
assert len(positions) == 70 + len(orders) + summary['stream_fills']
risk = rows('risk.txt')
assert len(risk) == 4*len(positions)
for i, (_, cusip, *fields) in enumerate(positions):
    a, b, c, total = [int(f.split('=')[1]) for f in fields]
    assert a+b+c == total
    _, product, unit, quantity, exposure = risk[4*i]
    assert product == cusip and int(quantity) == total
    assert abs(float(unit)*total - float(exposure)) < 1e-5
    assert [r[1] for r in risk[4*i+1:4*i+4]] == ['FrontEnd','Belly','LongEnd']
inquiries = rows('allinquiries.txt')
assert len(inquiries) == 210
for i in range(0,210,3):
    group = inquiries[i:i+3]
    assert [r[-1] for r in group] == ['RECEIVED','QUOTED','DONE']
    assert len({tuple(r[1:5]) for r in group}) == 1
    assert group[1][-2] == group[2][-2]
    assert ticks(group[1][-2]) == 99*256 + (1 if group[0][3]=='BUY' else -1)
print('Integration tests passed')
