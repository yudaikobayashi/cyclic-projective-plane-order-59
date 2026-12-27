# sum.py : add up the two parts of each CPU control run (unpack the *.log.xz files first: xz -dk *.log.xz)
from collections import Counter
for n in (41, 43):
    h = Counter(); tot = 0
    for k in (0, 1):
        for l in open(f"p{n}_{k}.log"):
            a = l.split()
            if a[:1] == ["finished"]: tot += int(a[2])
            if a[:1] == ["hist"]: h[int(a[1])] += int(a[2])
    print(f"n={n}: nodes {tot} = {h[0]} at depth 0 + {tot - h[0]} below the root options; per depth {sorted(h.items())}")
