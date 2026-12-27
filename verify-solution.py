# verify-solution.py : re-check of the recorded set, sharing no code with the search programs or classify.py.
#   python verify-solution.py [gpu59/run59/sols.txt]
# Checks that every recorded set is a planar difference set in Z_3541 fixed by x -> 59x,
# and that it equals t*S + g for a Singer set S built from F_59[x]/(x^3 - x - c).
import sys
q = 59; v = q * q + q + 1; k = q + 1
path = sys.argv[1] if len(sys.argv) > 1 else "gpu59/run59/sols.txt"

def planar(D):
    diffs = {(a - b) % v for a in D for b in D if a != b}
    return len(set(D)) == k and len(diffs) == v - 1 == k * (k - 1)

# F_{q^3} = F_q[x]/(x^3 - x - c); elements are triples (a0, a1, a2) = a0 + a1 x + a2 x^2
def make_field(c):
    def mul(a, b):
        r = [0] * 5
        for i in range(3):
            for j in range(3): r[i + j] = (r[i + j] + a[i] * b[j]) % q
        for d in (4, 3):                      # x^3 = x + c
            t = r[d]; r[d] = 0; r[d - 2] = (r[d - 2] + t) % q; r[d - 3] = (r[d - 3] + t * c) % q
        return (r[0], r[1], r[2])
    return mul

def singer():
    # x^3 - x - c irreducible over F_q, and x of order divisible by v in F_{q^3}^* / F_q^* (v is prime: x not in F_q suffices)
    for c in range(1, q):
        if all((t * t * t - t - c) % q for t in range(q)):
            mul = make_field(c); S = []; e = (1, 0, 0)
            for i in range(v):
                if e[2] == 0: S.append(i)     # x^i lies in the plane a2 = 0
                e = mul(e, (0, 1, 0))
            assert e[1] == 0 and e[2] == 0, "x^v is not in F_q"
            assert planar(S), "Singer construction failed"
            return c, S

c, S = singer()
inv_k = pow(k, -1, v); nsets = 0
for line in open(path):
    if not line.startswith("sol"): continue
    D = sorted(int(t) for t in line.split()[1:]); Dset = set(D); nsets += 1
    assert planar(D), "not a planar difference set"
    assert {q * x % v for x in D} == Dset, "not fixed by the multiplier"
    # t*S + g = D forces k*g = sum(D) - t*sum(S), so g is determined by t
    hits = []
    for t in range(1, v):
        g = (sum(D) - t * sum(S)) * inv_k % v
        if {(t * x + g) % v for x in S} == Dset: hits.append((t, g))
    assert hits, "NOT equivalent to the Singer set"
    print(f"set {nsets}: planar difference set in Z_{v}, fixed by x -> {q}x, equal to t*S + g for (t, g) = {hits[0]}"
          f" ({len(hits)} pairs), S = Singer set from x^3 - x - {c}")
assert nsets > 0, "no sets read"
print("ALL OK")
