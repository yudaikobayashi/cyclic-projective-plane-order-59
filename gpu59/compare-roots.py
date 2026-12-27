# compare-roots.py dirA dirB : compare, root option by root option, the number of nodes below it
# in two run directories that share the same roots.txt (journal.txt and roots.txt must be unpacked).
# Used to compare the sample pre-run (1,497 random root options, split budget 2e6) with the full run (split budget 1e7).
import sys, os
def per_root(rd):
    nroot = sum(1 for l in open(os.path.join(rd, "roots.txt")) if l.startswith("r "))
    parent = {}; nxt = nroot; nodes = {}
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
                for _ in range(k): parent[nxt] = i; nxt += 1
    def top(i):
        while i >= nroot: i = parent[i]
        return i
    tot = {}; pending = set()
    for i in range(nxt):
        r = top(i)
        if i in nodes: tot[r] = tot.get(r, 0) + nodes[i]
        else: pending.add(r)
    return {r: t for r, t in tot.items() if r not in pending}, nroot
A, n1 = per_root(sys.argv[1]); B, n2 = per_root(sys.argv[2]); assert n1 == n2
common = sorted(set(A) & set(B)); diff = [r for r in common if A[r] != B[r]]
print(f"root options complete in both: {len(common)}; nodes {sum(A[r] for r in common)} vs {sum(B[r] for r in common)}; differing: {len(diff)}")
for r in diff[:10]: print(" ", r, A[r], B[r])
