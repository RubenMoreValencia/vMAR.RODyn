#!/usr/bin/env python3
"""Independent references for the eight scoped cases. Python standard library."""
import csv
import math
import subprocess
import sys

if len(sys.argv)!=2:
    raise SystemExit("usage: python3 reference/oracle_eight.py executable")
p=subprocess.run([sys.argv[1]],capture_output=True,text=True,check=True)
rows=list(csv.DictReader(p.stdout.splitlines()))
expected={
    "F1":(math.exp(-0.1),4,0),
    "F2":(2,2,10),
    "F3":(0,9,3),
    "F4":(10*math.exp(-0.2),10*(1-math.exp(-0.2)),0),
    "F5":(1,1,2.5),
    "F6":(2*(1-math.exp(-0.1)),2*math.exp(-0.2),1),
    "F7":(0,0.25,-1),
    "F8":(5,3,0.75),
}
if len(rows)!=8 or {r["family"] for r in rows}!=set(expected):
    raise SystemExit("missing or duplicate families")
worst=0
for row in rows:
    ref=expected[row["family"]]
    values=[float(row["metric"+str(i)]) for i in (1,2,3)]
    if not all(map(math.isfinite,values)):
        raise SystemExit("nonfinite")
    err=max(abs(a-b) for a,b in zip(values,ref))
    worst=max(worst,err)
    if err>5e-7:
        raise SystemExit(f'{row["family"]}: error={err}')
print(f"RODyn eight-family Python PASS: cases=8 max_error={worst:.3g}")
