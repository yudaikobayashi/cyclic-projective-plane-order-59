# sample_est.py rundir : 無作為に選んだ根の選択肢(SEL=rand)の部分木ノード数を journal から集計し、全体を推定する
import sys, os, math, statistics
rd = sys.argv[1]
nroot = sum(1 for l in open(os.path.join(rd, "roots.txt")) if l.startswith("r "))
root = {}; nxt = nroot; nodes = {}
def top(i):
    while i >= nroot: i = root[i]
    return i
for line in open(os.path.join(rd, "journal.txt")):
    a = line.split()
    if not a or a[-1] != 'E': continue
    i, nn = int(a[1]), int(a[2])
    if i in nodes: continue
    nodes[i] = nn
    if a[0] == 'S':
        ng = int(a[3]); p = 4
        for _ in range(ng):
            np_ = int(a[p + 3]); p += 4 + np_; k = int(a[p]); p += 1 + k
            for _ in range(k): root[nxt] = i; nxt += 1
per = {}
for i, nn in nodes.items():
    r = top(i); per[r] = per.get(r, 0) + nn
xs = list(per.values()); n = len(xs); m = statistics.mean(xs); sd = statistics.pstdev(xs)
print(f"root items in sample {n}, nodes {sum(xs)}, mean {m:.4g}, sd {sd:.4g}, max {max(xs)}, zero {sum(1 for x in xs if x == 0)}")
print(f"estimate total = {nroot} x mean = {nroot * m:.4g} (se {nroot * sd / math.sqrt(n):.3g})")
xs.sort(reverse=True); print("largest:", xs[:10])
