# pick.py journal N seed out : random children from S lines of a journal -> items file "minId depth nS s..."
import sys, random
jf, N, seed, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
ch = []
for line in open(jf):
    a = line.split()
    if not a or a[0] != 'S' or a[-1] != 'E': continue
    ng = int(a[3]); p = 4
    for _ in range(ng):
        assert a[p] == 'G'; mn, dep, np_ = int(a[p+1]), int(a[p+2]), int(a[p+3]); pre = a[p+4:p+4+np_]; p += 4 + np_
        k = int(a[p]); p += 1
        for o in a[p:p+k]:
            o = int(o); S = pre + [str(o & 0xFFFF)] + ([str(o >> 16)] if (o >> 16) != 0xFFFF else [])
            ch.append((mn, dep, S))
        p += k
random.seed(seed); sel = random.sample(ch, min(N, len(ch)))
from collections import Counter
print(len(ch), "children; picked depths", sorted(Counter(c[1] for c in sel).items()))
with open(out, 'w') as f:
    for mn, dep, S in sel: f.write(f"{mn} {dep} {len(S)} {' '.join(S)}\n")
