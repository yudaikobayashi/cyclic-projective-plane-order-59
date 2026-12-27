# Cyclic projective planes of order 59 are Desarguesian (single GPU search)

**Claim (computer-assisted, single run).** Every cyclic projective plane of order 59 is Desarguesian. Equivalently,
every (3541, 60, 1) difference set in Z_3541 is equivalent to a Singer difference set
(equivalence: D ↦ tD + g with t a unit of Z_3541 and g ∈ Z_3541).

The evidence is one exhaustive search of 455,896,370,716 nodes, run on one graphics card. It finds exactly one set in
normal form, and that set is a Singer set.

> **Reliability: lower than for orders 41, 43 and 47.** This result rests on a **single GPU implementation**, run **once**,
> on **consumer hardware without ECC memory** (one GeForce RTX 4070 Ti SUPER). It has **not been reproduced independently**,
> neither by a second program nor by a second run. The results for orders 41, 43 and 47 in
> [cyclic-projective-planes-orders-41-43-47](https://github.com/yudaikobayashi/cyclic-projective-planes-orders-41-43-47)
> each rest on at least two complete searches by independently written CPU programs; this one does not, and should be
> read as "very likely, awaiting an independent check". What was cross-checked and what was not is listed under
> [Reliability](#reliability).

> Most derivations and programs were made by AI (Claude, Anthropic) under the author's direction. Not peer reviewed.

Order 53 remains open: nothing is claimed about it. So the statement "every cyclic projective plane of order n is
Desarguesian" is now supported for all n ≤ 49 and for n = 59, with 53 as a gap.

## Relation to known results

The conjecture that every finite cyclic projective plane is Desarguesian splits into (i) the order is a prime power and
(ii) for each prime power the cyclic plane is unique.

- (i): by Gordon (1994) and Baumert–Gordon (2004), a cyclic planar difference set of order n < 2·10⁹ exists only for
  prime powers n. Not touched here.
- (ii): Huang and Schmidt (Des. Codes Cryptogr. 50 (2009) 253–266) proved it for all n < 41 and for
  n ∈ {121, 125, 128, 169, 256, 1024}. Before that: Hall (1956) for n ∈ {2, 3, 4, 5, 7, 8, 9, 11, 13, 16, 25, 27, 32},
  Bruck (1960) for n ∈ {49, 64, 81}, Law and Wong (2008) for n ∈ {121, 256}.
- S. Hande, *Uniqueness of cyclic projective planes of order m² for twenty-five new values of m* (preprint,
  Hexagon 2612.00998v1, December 2026, [PDF](https://hexagonmath.org/pdf/2612.00998)) proves (ii) for 25 further orders,
  all of the form m². Its introduction says that (ii) "is known only for small orders" and lists the results above;
  its Section 9 says that no classification is known for m ∈ {41, 43, 47}.
- Orders 41, 43, 47: the repository linked above (December 2026, same author, AI-produced, not peer reviewed).
- **Order 59: we found no earlier treatment.** Searched on 2026-12-28: the texts of Huang–Schmidt (author-hosted
  version) and of the Hande preprint, including their reference lists; web searches for later work on uniqueness or
  classification of cyclic planes and cyclic planar difference sets; D. M. Gordon's public list of recent
  computer- and AI-assisted results on difference sets (https://dmgordon.org/AI_Results/, latest entry 2026-12-22; it
  contains the Hande preprint and no entry on orders 41 to 59). MathSciNet and zbMATH were not available, and the
  Law–Wong, Bruck and Hall papers were not read in the original (their results are quoted from Huang–Schmidt and
  Hande). If order 59 has been settled elsewhere, this repository should be read as a verification of that result.
- The reduction uses Hall's multiplier theorem (for a planar difference set of prime order q, q is a multiplier), as
  quoted in Huang–Schmidt, Result 4. This is the multiplier *theorem* (case p > λ = 1), not the multiplier conjecture.

## Method

q = 59, v = q² + q + 1 = 3541 (a prime), k = 60. "Orbit" means an orbit of x ↦ qx on Z_v; since q³ ≡ 1 (mod v) the
non-zero orbits have size 3, and there are 1180 of them. Details and proofs of the reductions: [`notes.md`](notes.md).

1. **Multiplier.** q is a multiplier of D, and exactly one translate of D is fixed by x ↦ qx. So D is a union of 20
   orbits of size 3 (0 ∉ D because 3 | k).
2. **Normalisation.** The units of Z_v act regularly on the non-zero elements, so D may be multiplied until it contains 1.
   There are still 20 ways of doing this (one for each orbit of D). The *least-ratio rule* selects among them: number
   the orbits; among the 20 normalised copies of D take one whose smallest orbit index (other than the orbit of 1) is
   minimal, say m. In that copy, every ratio Y/X of two distinct orbits of D has index ≥ m. The search loops over the
   orbit Y₁ of index m (1179 choices, 586 of them admissible together with the orbit of 1) and rejects a partial set as soon as
   some ratio has index < m. With this rule the Singer class is found once.
3. **Exact cover.** Every non-zero orbit of differences must be covered exactly once. A node of the search holds a
   partial set S (a union of orbits whose differences are all distinct). It picks the uncovered difference orbit with
   the fewest ways of being covered (ties: least index) and branches over all of them; a way is one new orbit, or a
   pair of new orbits. Each completion of S is compatible with exactly one branch.
4. **Root options.** The CPU program (`cyc.cpp`) expands the first branching for every Y₁. This gives 370,855 *root
   options*, the initial work items (`roots.txt`).
5. **GPU traversal** (`gpu59/cyc59.comp`, a Vulkan compute shader; host `gpu59/gpu59.cpp`). 704 depth-first searches
   ("slots") run at once; each slot is one workgroup of 32 lanes that share the work inside a node (counting the covering
   options of all uncovered orbits, filtering candidates). The whole DFS stack of a slot lives in GPU memory (520 KB per
   slot), so a slot stops when the node budget of a dispatch (about 30 ms) is used up and continues in the next dispatch.
   The shader visits the same nodes as `cyc.cpp`: same branching orbit, same set of options, same pruning.
6. **Splitting.** When an item has used 10⁷ nodes, its unexplored options at every level of its stack are emitted as new
   items and the item is closed as "split". (Near the end of the run the limit drops to 2·10⁵ so that the last items
   are spread over the slots.) Explored nodes are counted in the parent, unexplored subtrees go to the children.
7. **Journal and resume.** For every finished item the host appends one line to `journal.txt`: `D id nodes kind E`
   (done) or `S id nodes groups… E` (split, with the full list of children). Item numbers are assigned in journal
   order, so the journal alone determines the set of all items. On restart, items with a line are skipped and all
   others are run again from their start. `check.py` reads the journal on its own and verifies that every root option
   and every child of every split has a completion line.
8. **Solutions.** A set reported by the GPU is re-verified on the host as a planar difference set before it is written
   to `sols.txt`. `classify.py` then compares the classes with a Singer set built from F_q[x]/(x³ + x + 1).

## Result

| | |
|---|---|
| root options | 370,855 (plus 586 root nodes on the CPU) |
| work items after splitting | 2,883,788 (875 splits), completion records missing: 0 |
| nodes | 455,896,370,716 |
| sets found | 1 |
| classes | 1, the Singer class |
| GPU | NVIDIA GeForce RTX 4070 Ti SUPER, Vulkan compute, 704 slots |
| time | 2026-12-24 17:22 to 2026-12-27 11:06; about 29 hours of GPU time at 4.4·10⁶ nodes/s (duty 0.5) |

The set found (`gpu59/run59/sols.txt`):

```
1 6 59 221 320 326 338 354 358 577 650 750 790 904 966 1033 1175 1251 1437 1478 1529 1552 1559 1686 1723 1758 1836 1846 2046 2067
2094 2174 2218 2237 2263 2305 2319 2320 2322 2416 2440 2487 2500 2509 2552 2684 2842 2850 2940 2989 3043 3152 3181 3307 3340 3386 3417 3456 3481 3492
```

The run was stopped and resumed twice from the journal (2026-12-24 20:40, host program rebuilt with one added line that
raises the priority of the host thread, because the first three hours had been starved of CPU and had finished only 70
items; 2026-12-25 22:04, after a reboot of the PC). Before the run, a sample of 1,497 random root options had predicted
4.07·10¹¹ nodes (standard error 0.32·10¹¹).

## Reliability

### What was cross-checked

All comparisons below are between the GPU shader and the CPU program `cycd.cpp` (= `cyc.cpp` plus a per-depth node
count), which must visit exactly the same nodes.

| n | v | GPU nodes below the root options | CPU | per depth | sets | class |
|---|---|---|---|---|---|---|
| 23 | 553 | 4,735 in total | 4,735 in total | equal | 1 | Singer |
| 29 | 871 | 46,856 in total | 46,856 in total | equal | 1 | Singer |
| 31 | 993 | 168,630 in total | 168,630 in total | equal | 1 | Singer |
| 37 | 1407 | 541,227 in total | 541,227 in total | equal | 1 | Singer |
| 41 | 1723 | 52,132,591 | 52,132,591 | equal (depths 1–10) | 1 | Singer |
| 43 | 1893 | 72,653,733 | 72,653,733 | equal (depths 1–11) | 2 | Singer |

- **Controls, n = 23 … 43.** Same shader, same host, the configuration files of the 41-43-47 repository. n = 41 is the
  case closest to n = 59 (v prime, no image-vector conditions); n = 23 … 37 and 43 also exercise the image-vector
  conditions and the orbits of size 1. Records: `gpu59/controls/`. For n = 41 and 43 the CPU counts were computed on
  2026-12-28 for this repository (`controls/cpu-41-43/`); the GPU counts are in `controls/logs/sess2.txt`. For
  n = 37 the GPU count can be recomputed from the included journal of a run that was split 566 times and interrupted
  four times (`controls/t37r`). For n = 23, 29, 31 the GPU totals and the per-depth comparison were read off the
  terminal and are recorded only in the work log; no GPU output file was kept (the CPU outputs are in `controls/logs/`).
- **300 random subtrees of n = 59** (nodes at depths 2–5 taken from the children of splits, `controls/logs/items59.txt`):
  GPU and CPU both give 87 dead ends and 557,167 nodes, with the same count at every depth
  (`controls/logs/sess3.txt`, `cpu_items59.txt`). This is 0.00012 % of the tree.
- **1,497 random root options of n = 59 were run twice on the GPU**: once in the sample run before the main run (split
  limit 2·10⁶) and once in the main run (split limit 10⁷). The node counts below each of the 1,497 root options agree
  (1,642,327,936 nodes in total, 0.36 % of the tree; `gpu59/compare-roots.py`, `gpu59/sample-prerun/`).
- **Splitting and resuming**: n = 37 with a split limit of 200 nodes, killed after 0.12 s four times, gives the CPU total
  (`controls/t37r`); n = 41 with a split limit of 5,000 gives the same total as without splitting (`controls/t41s`).
- **Completeness of the records**: `check.py` (journal only) finds all 2,883,788 items recorded. Every capacity limit
  in the shader raises an error flag that aborts the host; none occurred (`run.log`).
- **The set found** is checked by `verify-solution.py`, which shares no code with the search or with `classify.py`.
- **Size**: the node count is 1.5 standard errors above the sample estimate.

### What was not cross-checked

- **No second complete search of order 59.** 99.6 % of the tree was traversed once, by one program, on one GPU. A CPU
  rerun with `cyc.cpp` would take about 68 CPU-days; a rerun by the independent implementation 2 of the 41-43-47
  repository would take much longer. Neither was done.
- **Hardware.** Consumer GPU and PC without ECC memory, 29 hours of GPU time. A silent fault that wrongly prunes a
  branch would hide a set and would not show in any check above. The node total cannot be compared with anything.
- **One shader compiler, one driver, one GPU model.** A miscompilation that only shows in states not reached by the
  controls and samples would go unnoticed.
- **Shared code.** The GPU host includes `cyc.cpp` for the tables, the normalisation and the root options. The
  CPU–GPU comparisons therefore test the shader's traversal only. `cyc.cpp` itself was checked against an independent
  program for n ≤ 47 (in the 41-43-47 repository), not for n = 59.
- **The theorem depends on the least-ratio rule.** For orders 41, 43, 47 a second program using only the elementary
  normalisation confirmed the result; here there is none. The rule is proved in `notes.md`, Section 2.
- **No certificate of exhaustiveness**, nothing formalised.
- **The first three hours ran an earlier build** of the host (without the thread-priority line; 70 items, all dead
  ends of 0 nodes). Its exact source was not kept separately.
- **A solution could in principle be lost at a kill** in the instant between the journal line of an item and the write
  to `sols.txt`. The host writes and flushes solutions before it flushes the journal, so this needs the C library to
  flush the journal by itself at that moment. The two stops were not checked for this beyond the journal being intact.

## Checking the included records

Python 3 and `xz`. Nothing is recomputed; this takes a few seconds.

```
python verify-solution.py                      # prints ALL OK

cd gpu59
xz -dk run59/journal.txt.xz run59/roots.txt.xz
python check.py run59                          # compare with run59/check.txt: ... missing 0 ... COMPLETE
python ../classify.py 3541 59 run59/sols.txt   # compare with run59/result.txt

xz -dk sample-prerun/journal.txt.xz && cp run59/roots.txt sample-prerun/
python compare-roots.py sample-prerun run59    # root options complete in both: 1497; ... differing: 0
```

## Reproducing

Windows, GCC (MinGW-w64), the Vulkan SDK (for `glslc` and the headers; 1.4.357.0 was used), a GPU with Vulkan 1.3.
The host uses the Win32 API and is not portable as it stands.

```
cd gpu59
glslc -fshader-stage=compute --target-env=vulkan1.3 -O cyc59.comp -o cyc59.spv
g++ -O2 -std=c++17 -I "$VULKAN_SDK/Include" gpu59.cpp -o gpu59.exe -L "$VULKAN_SDK/Lib" -lvulkan-1
g++ -O2 -o cycd.exe cycd.cpp

SEL=all ./gpu59.exe cfg_n41.cfg t41 && python check.py t41            # control, about 12 s
python ../classify.py 1723 41 t41/sols.txt

DUTY=1.0 bash run59.sh                                               # order 59: about 29 GPU hours
# pause: touch run59/PAUSE   resume: rm run59/PAUSE   after a kill: run the same command again
```

`run59.sh` takes the lock, runs `gpu59.exe cfg_n59.cfg run59` with `SEL=all ITEMBUDGET=10000000 TARGETMS=30`, then
`check.py` and `classify.py`. `roots.txt` (11 MB, included compressed) is recomputed on the CPU in about 40 s if it is
absent. Environment variables of `gpu59.exe` are listed at the top of `gpu59.cpp`. A CPU comparison of chosen subtrees:
`cycd.exe cfg_n59.cfg paths items.txt out.sol` against `SEL=items:items.txt ITEMBUDGET=0 gpu59.exe cfg_n59.cfg dir`.

Changes made to the files for publication: `lock.sh` used an absolute path on the author's PC for the lock directory
(now `$GPU_LOCK` or a folder next to the script); the first line of the scripts in `controls/scripts/` and one path in
`controls/logs/sess4.txt` were absolute local paths; one comment in `cyc59.comp` pointed to the work log (now to
`notes.md`). Some comments in the sources and scripts are in Japanese.

## Files

```
cyc.cpp          CPU search program (identical to implementation-1/cyc.cpp of the 41-43-47 repository)
classify.py      equivalence classes and comparison with the Singer set (same origin)
prep.py          writes the configuration files (same origin)
verify-solution.py   independent check of the recorded set
notes.md         reductions with proofs, why the shader visits the same nodes, journal format
gpu59/
  cyc59.comp     compute shader            gpu59.cpp   host (includes ../cyc.cpp)     vkc.h   Vulkan helper
  cycd.cpp       cyc.cpp + per-depth node counts + "paths" mode (subtrees of given nodes)
  check.py       completeness of a journal     compare-roots.py   node counts per root option in two runs
  sample_est.py  size estimate from a sample   pick.py            random children of splits, for CPU comparison
  run59.sh, run59_resume.sh, lock.sh           scripts used for the run
  cfg_n*.cfg     configurations (n59: "v 3541 59 / forced 1 1 / ratio 1 0 3541")
  run59/         sols.txt, check.txt, result.txt, progress.txt, journal.txt.xz (78 MB unpacked), roots.txt.xz, run.log.xz
  sample-prerun/ journal of the sample run (1,497 random root options)
  controls/      t23 … t43, t37r, t41s (sets; journals where kept), logs/, scripts/, cpu-41-43/
```

Not included: executables and the compiled shader; the journals of the first n = 43 control and of a first
splitting test for n = 37 (written by an earlier build in a different line format that `check.py` does not read; the
n = 43 totals are in `controls/logs/sess2.txt`).

## References

- L. D. Baumert, D. M. Gordon, On the existence of cyclic difference sets with small parameters, Fields Inst. Commun. 41 (2004) 61–68.
- R. H. Bruck, Quadratic extensions of cyclic planes, Proc. Sympos. Appl. Math. 10 (1960) 15–44.
- D. M. Gordon, The prime power conjecture is true for n < 2,000,000, Electron. J. Combin. 1 (1994) R6.
- M. Hall, Jr., Cyclic projective planes, Duke Math. J. 14 (1947) 1079–1090.
- M. Hall, Jr., A survey of difference sets, Proc. Amer. Math. Soc. 7 (1956) 975–986.
- S. Hande, Uniqueness of cyclic projective planes of order m² for twenty-five new values of m, preprint,
  Hexagon 2612.00998v1 (December 2026), https://hexagonmath.org/pdf/2612.00998; code and data:
  https://github.com/square-order-planes/cyclic-planes-square-orders
- Y. Huang, B. Schmidt, Uniqueness of some cyclic projective planes, Des. Codes Cryptogr. 50 (2009) 253–266.
  Author-hosted version: https://personal.ntu.edu.sg/bernhard/Publications/pub/Singer.pdf
- H. F. Law, P. P. W. Wong, On quadratic extensions of cyclic projective planes, in: Algebraic Geometry and Its Applications, World Scientific (2008) 434–466.
- R. L. McFarland, B. F. Rice, Translates and multipliers of abelian difference sets, Proc. Amer. Math. Soc. 68 (1978) 375–379.
- J. Singer, A theorem in finite projective geometry and some applications to number theory, Trans. Amer. Math. Soc. 43 (1938) 377–385.
- Y. Kobayashi, Cyclic projective planes of orders 41, 43 and 47 are Desarguesian (2026),
  https://github.com/yudaikobayashi/cyclic-projective-planes-orders-41-43-47

## License

Text and data: CC BY 4.0 (`LICENSE`). Code: MIT (`LICENSE-CODE`). How to cite: `CITATION.cff`.
