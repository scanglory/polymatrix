"""Check inventory integrity and count classifications, not hardware equivalence."""
from pathlib import Path
from collections import Counter
import csv

def read(kind,n):
    with Path(f"docs/matriarch-{kind}.csv").open() as f:
        rows=list(csv.DictReader(f))
    assert len(rows)==n and all(None not in row and all(row.values()) for row in rows)
    return rows

tasks=read("controls",68)
assert len({r["Player task"] for r in tasks})==68
print("Playing tasks",dict(Counter(row["Status"] for row in tasks)))
jacks=read("jacks",90)
assert len({(r["Module"],r["Jack"],r["Direction"]) for r in jacks})==90
counts=Counter(row["Direction"] for row in jacks)
assert counts==dict(In=49,Out=33,Parallel=8)
print("Mapped endpoint roles",dict(counts))
settings=read("globals",55)
assert [r["Setting"] for r in settings]==[f"{g}.{i}" for g,n in
        [(0,10),(1,10),(2,10),(3,10),(4,10),(5,3),(10,2)] for i in range(1,n+1)]
assert all(Path(r["Source"]).is_file() for r in settings)
print("Global settings",dict(Counter(row["Status"] for row in settings)))

# Separate the two scopes to prevent a broad playing-task count from
# being reported as a percentage of the entire instrument.
assert all(r["Status"] in {"Available", "Partial", "Missing"} for r in tasks)
assert all(r["Status"] in {"Available", "Partial", "Missing", "Hardware"} for r in settings)
applicable = [r for r in settings if r["Status"] != "Hardware"]
for label, rows, field in (("Playing tasks", tasks, "Player task"),
                           ("Software globals", applicable, "Manual control")):
    gaps = [r for r in rows if r["Status"] != "Available"]
    print(f"{label} — {len(rows)-len(gaps)} of {len(rows)} available")
    for row in gaps:
        print(" ", row["Status"], row.get("Setting", ""), row[field])
provisional=[r for r in tasks if r["Provisional software credit"]=="Yes"]
assert all(r["Provisional software credit"] in {"Yes","No"} for r in tasks)
assert all(r["Status"]=="Partial" and r["Player task"] in {
    "Replicate note assignment under steals and releases",
    "Drive mixer into saturation"} for r in provisional)
available=sum(r["Status"]=="Available" for r in tasks)
print(f"Provisional software coverage {available+len(provisional)}/{len(tasks)} "
      f"({available} available + {len(provisional)} assumed)")
print("Overall equivalence and sound similarity remain unmeasured.")
