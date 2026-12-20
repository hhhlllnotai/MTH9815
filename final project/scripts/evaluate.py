"""Compare equal hedge notionals and replay the unskewed counterfactual."""
import csv
import json
import sys
from pathlib import Path

folder = Path(sys.argv[1])
summary = json.loads((folder / 'validation.json').read_text())
n = summary['updates'] // 7
# With identical mids, unskewed quotes never cross the external book.
# Reconstruct the hedge-only position and read actual inventory from history.
def records(name):
    with (folder / name).open() as f:
        yield from csv.reader(f)

positions = records('positions.txt')
for _ in range(70):
    next(positions)
base, actual = {}, {}
sq_base = sq_actual = cost = 0
for i, (_, key, oid, side, price, size) in enumerate(records('executions.txt')):
    step = i // 7 * 6
    weight = min(6, n-step)
    sign = 1 if side == 'BUY' else -1
    whole, part = price.split('-')
    ticks = int(whole)*256 + int(part[:2])*8 + int(part[2].replace('+','4'))
    mid = 101*256 - abs(step%1024-512)
    assert (ticks-mid)*sign == 1 and int(size)==10000000
    cost += sign*(ticks-mid)*int(size)/25600
    base[key] = base.get(key,0) + sign*int(size)
    for change in (sign*int(size), -sign*1000000):
        row = next(positions)
        actual[key] = actual.get(key,0) + change
        assert row[1] == key and int(row[-1].split('=')[1]) == actual[key]
    sq_base += weight*base[key]**2
    sq_actual += weight*actual[key]**2
assert next(positions,None) is None and len(base)==7
assert i+1 == summary['executions'] == summary['stream_fills']
assert abs(cost*1.5-summary['hedge_cost_saving_usd']) < .01
result = dict(updates=7*n, hedge_cost_usd=cost, uniform_cycle_cost_usd=cost*2.5,
              hedge_savings_usd=cost*1.5, stream_crossing_cost_usd=cost/10,
              unskewed_rms_face=(sq_base/(7*n))**.5,
              skewed_rms_face=(sq_actual/(7*n))**.5,
              rms_reduction_pct=100*(1-(sq_actual/sq_base)**.5))
print(json.dumps(result, indent=2))
(folder/'strategy.json').write_text(json.dumps(result,indent=2)+'\n')
