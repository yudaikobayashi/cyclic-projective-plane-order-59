# check.py rundir : 全項目(根の選択肢 + 分割で生じた子)に完了記録があるかを journal から独立に確かめ、ノード数を合計する
import sys, os
rd = sys.argv[1]
nroot = sum(1 for l in open(os.path.join(rd, "roots.txt")) if l.startswith("r "))
rootnodes = [int(l.split()[1]) for l in open(os.path.join(rd, "roots.txt")) if l.startswith("rootnodes")][0]
total = nroot; done = {}; nodes = 0; splits = 0; bad = 0
for line in open(os.path.join(rd, "journal.txt")):
    a = line.split()
    if not a or a[-1] != 'E': bad += 1; continue
    i, nn = int(a[1]), int(a[2])
    if i in done: continue          # a re-run after restart: first record counts
    done[i] = a[0]; nodes += nn
    if a[0] == 'S':
        splits += 1; ng = int(a[3]); p = 4
        for _ in range(ng):
            np_ = int(a[p + 3]); p += 4 + np_; k = int(a[p]); p += 1 + k; total += k
missing = len(set(range(total)) - set(done)); assert all(i < total for i in done)
print(f"items {total} (roots {nroot}), recorded {len(done)}, missing {missing}, splits {splits}, incomplete lines {bad}")
print(f"nodes: root {rootnodes} + items {nodes} = {rootnodes + nodes}")
print("COMPLETE" if missing == 0 else "NOT COMPLETE")
