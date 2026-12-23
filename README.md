# C(15,6,3) = 31

How few groups of 6, drawn from 15 people, guarantee that every 3 people share a group? **31.** The covering-design tables have listed this as "30 or 31" since the 1990s.

*Mostly AI-generated: the search and this README by Claude Opus 5.5, the proof code by GPT-6 Astra (Codex), `refute.cpp` by Claude Opus 5.6.*

## 31 is enough

`cover31.txt` lists 31 groups (from the La Jolla Covering Repository):

```sh
python3 check_cover.py   # OK: 31 groups of 6 cover all 455 trios of 15 people
```

## 30 is not

Suppose 30 groups work. Each pair of people is in ≥ 4 groups, since those groups must cover the pair's 13 other people, 4 at a time. So each person is in ≥ ⌈14·4/5⌉ = 12 groups, and 30·6 = 15·12 forces exactly 12.

Take any person and remove them from their 12 groups. What remains is 12 groups of 5 from the other 14 people covering every pair: that person's *shape*. Up to relabelling there are exactly 28,162 shapes, listed in `proof/links_14_5_12.g6`; nauty 2.9.3 regenerates the file byte for byte with `genbg -d5:4 -D5:12 -Y1 12 14 60:60`.

Fix an order on the shapes and pick the person whose shape comes first. For each of the 28,162 shapes, the program shows that no 30-group arrangement has it as the first shape, with no other person's shape earlier. Each case becomes a SAT instance proven unsatisfiable, and the proof is checked. [`proof/PROOF.md`](proof/PROOF.md) gives the argument in one page.

## Check it in two minutes

`refute.cpp` is one short file with no SAT solver, and it shares no code with `proof/`. It needs a C++17 compiler.

```sh
c++ -O3 -std=c++17 -o refute refute.cpp
./refute proof/links_15_7_7.g6 16 8 14      # can it say yes? finds the known 14-block (16,8,3) covering
for i in 0 1 2 3; do ./refute proof/links_14_5_12.g6 15 6 30 $i 4 & done; wait    # 90 s on 4 cores
```

The four lines should say 7041, 7041, 7040 and 7040 "of 28162 links", and each should end "coverings found: 0".

## Check the full proof

Needs `uv`, a C++17 compiler and `cadical` (tested with 3.0.1) on PATH.

```sh
cd proof
./controls                                                 # 10 s: the same engine gets C(17,8,3) = 18 and C(16,8,3) = 14 right
./prove_all links_14_5_12.g6 --jobs 2 --out rerun.jsonl    # about an hour: re-proves all 28,162 cases, prints PROVEN
```

To audit the recorded run without re-running: `gunzip -k results.jsonl.gz && uv sync --frozen && ./summarize results.jsonl`.

**What you trust:**

- That the 28,162 shapes are complete. genbg lists them. Eric Dwares's generator, which uses neither nauty nor this list, gives the same totals: 1,380 patterns and 2,390,154 labelled links. `refute` prints both, and they are the column sums of the table in Section 6 of [his paper](https://hexagonmath.org/2612.05693v1).
- The ~1,300 lines of C++ and Python that build each case. 94% of cases are refuted there, before the solver runs: their SAT instance already contains the empty clause. `refute.cpp` rules out 30 groups without that code, taking the shapes in a different order.
- The 129-line LRAT checker.

The SAT solver itself is not trusted.

**Cross-checks:** Eric Dwares has since published a proof that uses neither this list nor a SAT solver ([paper](https://hexagonmath.org/2612.05693v1), [code](https://doi.org/10.5281/zenodo.25506934)). `refute.cpp` follows his method: join two shapes at a pair that meets most often, then fill in the other groups one person at a time. It keeps this repo's list and its trick of starting from the shape that comes first. Both proofs are AI work, and no person is known to have checked either.

## Why it's interesting

- It settles an entry in the covering-design tables that had been open for 30 years.
- AI agents did the work, and also made it believable: two independent implementations, checked proofs, adversarial review, and a full re-check that runs on a laptop.
- The trick that makes it cheap: root at the person whose shape comes first, so later cases have fewer shapes left. It should carry over to other cases where the lower bound is tight.
