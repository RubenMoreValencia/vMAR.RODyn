#!/usr/bin/env python3
"""Report step-size sensitivity for the fixed analytical example."""
import csv
import math
import subprocess
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: python3 reference/convergence_halfspace.py /path/to/rodyn_example")
hit = math.log(1.5)
print("step,rows,max_coordinate_error,event_time_error")
for step in (0.5, 0.25, 0.125, 0.0625, 0.03125, 0.015625):
    p = subprocess.run([sys.argv[1], str(step), str(round(4/step))],
                       capture_output=True, text=True, check=True)
    rows = list(csv.DictReader(p.stdout.splitlines()))
    errors, event_errors = [], []
    for row in rows:
        t = float(row["time"])
        if t <= hit:
            ref = (4-4*math.exp(-t), 4-2*math.exp(-t))
        else:
            d = (2/3)*math.exp(-(t-hit))
            ref = (2-d, 2+d)
        errors.append(max(abs(float(row["x1"])-ref[0]), abs(float(row["x2"])-ref[1])))
        if int(row["event"]):
            event_errors.append(abs(float(row["event_time"])-hit))
    if not rows or len(event_errors) != 1:
        raise SystemExit("invalid trajectory or event count")
    print(f"{step:.8g},{len(rows)},{max(errors):.9g},{event_errors[0]:.9g}")
