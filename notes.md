# Notes: cyclic projective planes of order 59

AI-produced (Claude, Anthropic) under the author's direction. Not peer reviewed. Read the reliability statement in
[`README.md`](README.md) first: the search below was run once, by one GPU program.

## 1. Statement

*q* = 59, *v* = *q*² + *q* + 1 = 3541 (prime), *k* = *q* + 1 = 60. A *planar difference set of order q* in Z_v is a
*k*-subset *D* such that every non-zero element of Z_v has exactly one representation *a* − *b* with *a*, *b* ∈ *D*.
*D* and *E* are *equivalent* if *E* = *tD* + *g* for a unit *t* and some *g*. The translates of *D* are the lines of a
projective plane of order *q* on which Z_v acts regularly, and every cyclic projective plane arises in this way.
The Singer difference set is {*i* : ω^i ∈ *W*}, ω a generator of F_{q³}^*, *W* a 2-dimensional F_q-subspace.

**Claim.** Every planar difference set of order 59 in Z_3541 is equivalent to the Singer difference set. Hence every
cyclic projective plane of order 59 is Desarguesian.

"Hence" uses only the trivial direction: equivalent difference sets give isomorphic planes.

## 2. Reductions (with proofs)

Let *D* be a planar difference set of order *q* = 59 in Z_v.

**N1 (multiplier).** By Hall's multiplier theorem (as quoted in Huang–Schmidt, Result 4), *qD* = *D* + *h* for some
*h*. Since gcd(*k*, *v*) = 1 there is a unique *g* with Σ(*D* + *g*) = 0, and then *q*(*D* + *g*) is a translate of *D*
with element sum 0, hence equals *D* + *g*. So we may assume *qD* = *D*. As *q*³ ≡ 1 (mod *v*) and *v* is prime, the
orbits of *x* ↦ *qx* are {0} and 1180 orbits of size 3. *k* = 60 ≡ 0 (mod 3), so 0 ∉ *D* and *D* is a union of 20 orbits
of size 3. If *D* and *D* + *g* are both *q*-fixed then (*q* − 1)*g* = 0, so *g* = 0: the *q*-fixed sets equivalent to
*D* are exactly the sets *tD*, *t* a unit.

**N2 (least-ratio rule).** Let *Q* = Z_v^* / ⟨*q*⟩, a group of order 1180 whose elements are the non-zero orbits; write
*e* for the orbit of 1. A *q*-fixed set *D* is a 20-subset Λ of *Q*, and multiplying *D* by a unit *t* multiplies Λ by
the class of *t*. Fix a numbering id : *Q* → {0, 1, …} of the orbits (the one used by the program).

For *X* ∈ Λ the set *X*⁻¹Λ contains *e*. Put μ(Λ′) = min{id(*Y*) : *Y* ∈ Λ′, *Y* ≠ *e*} for a set Λ′ containing *e*.
Choose *X*₀ ∈ Λ with μ(*X*₀⁻¹Λ) minimal and replace Λ by *X*₀⁻¹Λ (that is, *D* by an equivalent set). Call the new
set Λ again and put *m* = μ(Λ). Then:

- (a) *e* ∈ Λ, and the orbit *Y*₁ with id(*Y*₁) = *m* lies in Λ;
- (b) for all *X* ≠ *Y* in Λ, id(*Y*/*X*) ≥ *m*.

Proof of (b): *Y*/*X* is an element ≠ *e* of *X*⁻¹Λ, and *X*⁻¹Λ is one of the sets over which the minimum was taken, so
id(*Y*/*X*) ≥ μ(*X*⁻¹Λ) ≥ *m*. ∎

So every equivalence class contains a *q*-fixed set satisfying (a) and (b) for some *m*. Condition (b) is inherited by
subsets, so it can be tested on partial sets. The search runs over all *Y*₁ ≠ *e* (1179 outer branches), puts *e* and
*Y*₁ into the set, and admits an orbit *X* only if all ratios *X*/*S* and *S*/*X* with the orbits *S* already chosen
have id ≥ id(*Y*₁). This is the configuration `forced 1 1`, `ratio 1 0 3541` of `cyc.cpp`.

**Finite problem.** For each *Y*₁: find all unions *D* of 20 orbits of size 3 containing *e* and *Y*₁, satisfying (b)
with *m* = id(*Y*₁), such that *D* is a planar difference set. The claim follows if all sets found are equivalent to
the Singer set.

**Search.** The 1180 non-zero orbits are also the "classes" of differences: *D* is planar iff every class is covered
exactly once, where a pair of orbits (or one orbit with itself) covers the classes of its differences. A node holds a
partial set *S* (a union of orbits) whose differences are pairwise distinct. The candidate
set of the node is the set of orbits *X* such that *S* ∪ {*X*} is again such a set, satisfies (b), and has at most 60
elements. The node chooses the uncovered class with the fewest covering options (ties: least index), where an option
is a candidate *X* covering the class by its differences with *S* or with itself, or a pair of candidates *X*, *Y*
covering it by a difference between *X* and *Y*. Every planar completion of *S* covers the class in exactly one of
these ways, so the branching is exhaustive and the branches are disjoint. A set of 60 elements is tested directly.

## 3. Why the shader visits the same nodes as `cyc.cpp`

`cyc.cpp` recomputes the candidate set of a child from scratch (functions `sideOK` and `newClasses` applied to every
orbit). The shader filters the parent's candidates instead. The two agree for the following reason.

The conditions for *X* to be a candidate for *S* (all differences of *S* ∪ {*X*} distinct as classes, with the
condition on the lengths of periods; size ≤ *k*; image-vector conditions, absent for *v* = 3541; ratio rule) are all
inherited by subsets of *S*. So the candidate set of *S* ∪ {*Z*} is the set of candidates *X* of *S* that remain valid
after adding *Z*. For a candidate *X* of *S*, validity for *S* ∪ {*Z*} is equivalent to:

- (a) the size, image-vector and ratio conditions for the pair (*X*, *Z*);
- (b) the differences between *X* and *Z* are admissible (the table entry `pc[X, Z]` is defined);
- (c) the classes covered by *X* with *S* are disjoint from the classes newly covered by *Z*;
- (d) the classes of the differences between *X* and *Z* are not yet covered and are not among the classes covered by
  *X* with *S*.

With *x* a fixed representative of *X*, *q*-invariance and closure of the class sets under negation turn (c) into
"for *y* ∈ *D_S* ∪ *X* ∖ {*x*}, *x* − *y* is not a covered element" and (d) into "for *z* ∈ *Z*, *x* − *z* is not
covered, and for each element *g* of the class of *x* − *z*, *x* ± *g* ∉ *D_S* ∪ *X*". The shader implements these
tests. The choice of the branching class counts options exactly as `chooseAndOptions` in `cyc.cpp` does (including
its asymmetric test for pairs and its room condition), so the same class is chosen; the set of options is the same;
their order differs, which changes neither the nodes nor the sets found.

This argument is supported, not replaced, by the comparisons in the README: equal node counts at every depth for
n = 23 … 43 and for 300 random subtrees of n = 59.

## 4. Items, splitting, journal

- An *item* is a node given by (index of *Y*₁, depth, list of chosen orbits). The initial items are the 370,855 root
  options: the options of the first branching for each of the 586 outer branches whose pair {*e*, *Y*₁} is admissible.
  They are computed on the CPU by the code of `cyc.cpp` and stored in `roots.txt` (`r j i minId nS orbits…`, and
  `rootnodes 586`).
- A slot runs one item depth-first. When the item has used more nodes than the split limit, the unexplored options at
  every level of the stack are written out as child items, and the item ends with kind "split". The nodes visited so
  far are counted for the parent; every unexplored subtree is the subtree of exactly one child.
- Journal lines, written by the host when the GPU reports an item as finished:
  - `D id nodes kind E`: item `id` finished with `nodes` nodes; kind 0 = the item's set was rejected at once, 1 = explored.
  - `S id nodes G {G minId depth np p₁…p_np c o₁…o_c} E`: item `id` was split after `nodes` nodes into `G` groups;
    a group has a common prefix of `np` orbits and `c` children, each given by its option `o` (one orbit, or two
    packed as a | b·2¹⁶, with b = 65535 for none). The children get the next free item numbers in journal order.
  - A line without the final `E` is incomplete and ignored.
- Resume: the host rebuilds the item list from `roots.txt` and the `S` lines, marks the items that have a line, and
  queues the rest. Items that were running at the stop are run again from their start.
- `check.py` does the same reconstruction independently of the host and reports the number of items, the number of
  items with a line, and the node total. For the run: 2,883,788 items, none missing, 875 splits,
  586 + 455,896,370,130 = 455,896,370,716 nodes.

## 5. Sources read for this repository

Huang–Schmidt (author-hosted version: abstract, Section 1, Result 4, Section 4 up to Theorem 28, references);
Hande (abstract, Section 1, Section 9, references); the abstract of Feng–Kang–Kölsch–Schmidt–Xiang,
*Counterexamples to the multiplier conjecture for abelian difference sets* (arXiv:2612.09665; noncyclic groups with
gcd(v, n) > 1, not relevant to N1); D. M. Gordon's list https://dmgordon.org/AI_Results/ (2026-12-28). The
attributions to Hall, Bruck and Law–Wong are taken from Huang–Schmidt and Hande. Hall (1947) was not read; the
multiplier theorem is used as quoted in Huang–Schmidt.
