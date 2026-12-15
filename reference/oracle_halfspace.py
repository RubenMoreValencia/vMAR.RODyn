#!/usr/bin/env python3
"""Independent analytical oracle for the example, using only Python stdlib."""
import csv
import math
import subprocess
import sys

if len(sys.argv) != 2:
    raise SystemExit("usage: python3 reference/oracle_halfspace.py /path/to/rodyn_example")
run = subprocess.run([sys.argv[1], "0.05", "240"], check=True, capture_output=True, text=True)
rows = list(csv.DictReader(run.stdout.splitlines()))
hit = math.log(1.5)
max_error = max_guard = max_event_error = 0.0
events = 0
for row in rows:
    t, x1, x2 = (float(row[k]) for k in ("time", "x1", "x2"))
    if t <= hit:
        ref = (4.0 - 4.0*math.exp(-t), 4.0 - 2.0*math.exp(-t))
    else:
        d = (2.0/3.0)*math.exp(-(t-hit))
        ref = (2.0-d, 2.0+d)
    max_error = max(max_error, abs(x1-ref[0]), abs(x2-ref[1]))
    max_guard = max(max_guard, x1+x2-4.0)
    if int(row["event"]):
        events += 1
        max_event_error = max(max_event_error, abs(float(row["event_time"])-hit))
if not rows or events != 1 or max_error > 2e-7 or max_guard > 2e-11 or max_event_error > 2e-7:
    raise SystemExit(f"FAIL rows={len(rows)} events={events} error={max_error} guard={max_guard} event_error={max_event_error}")
print(f"RODyn analytical Python oracle PASS: rows={len(rows)} events={events} max_error={max_error:.3g} max_violation={max_guard:.3g} event_error={max_event_error:.3g}")
