#!/usr/bin/env python3
"""Independent feasibility and analytic dual bounds for the factory example."""
import csv
import math
import subprocess
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: python3 reference/oracle_resources.py /path/to/rodyn_resources_example")
p = subprocess.run([sys.argv[1]], capture_output=True, text=True, check=True)
rows = list(csv.DictReader(p.stdout.splitlines()))
if len(rows) != 320:
    raise SystemExit("unexpected number of rows")
max_violation = max_gap = 0.0
previous = 0.0
for i, row in enumerate(rows):
    x, y, b1, b2, obj = (float(row[k]) for k in ("x1", "x2", "b1", "b2", "objective"))
    if not all(map(math.isfinite, (x, y, b1, b2, obj))):
        raise SystemExit("nonfinite output")
    violation = max(0, -x, -y, x+y-b1, 2*x+y-b2)
    # Dual witness lambda=(1,1) gives A^T lambda=(3,2)=c.
    gap = b1+b2-obj
    max_violation = max(max_violation, violation)
    if violation > 1e-8 or abs(obj-(3*x+2*y)) > 1e-8 or gap < -1e-8:
        raise SystemExit(f"invalid row {i}: violation={violation} gap={gap}")
    if i != 160 and obj < previous-1e-8:
        raise SystemExit(f"objective decreased at row {i}")
    if i == 159:
        max_gap = abs(gap)
    previous = obj
final_gap = abs(float(rows[-1]["b1"])+float(rows[-1]["b2"])-float(rows[-1]["objective"]))
if max_gap > 1e-5 or final_gap > 1e-5 or float(rows[160]["jump_scale"]) >= 1:
    raise SystemExit(f"FAIL static_gap={max_gap} final_gap={final_gap}")
print(f"RODyn H04 Python PASS: rows={len(rows)} max_violation={max_violation:.3g} "
      f"static_gap={max_gap:.3g} final_gap={final_gap:.3g}")
