# Booker search for primitive solutions of x³ + y³ + z³ = 375

This package searches directly for integer triples satisfying

```text
x^3 + y^3 + z^3 = 375,   gcd(x,y,z) = 1.
```

`search375.py` runs a compiled C++17/GMP worker, verifies every returned triple
with Python integers, saves exact completed intervals, and supports parallel
local tasks and resumption. The default search is primitive. A separate,
portable reference implementation covers full finite `(d,z)` rectangles for
small cross-checks, including small and repeated coordinates.

The native method enumerates `d=|x+y|`, constructs cube roots modulo prime powers,
combines them with CRT, and sieves the resulting progressions before exact square
tests. Its additions for 375 are:

- The cubic-reciprocity restriction `z == 14/d^2 (mod 81)` for the **signed**
  distinguished coordinate, with correct sign conversion internally.
- Full singular roots at `5^e`, including all 25 roots for every `e >= 3`.
- Primitive rejection of `v5(d)=1,2` and early rejection when
  `v5(375-z^3) != v5(d)` in the `125 | d` branch.
- Adaptive selection of one auxiliary square-sieve prime and CRT lifting of
  long progressions, followed by bit-parallel sieving at the remaining primes.
- An optional independent absolute cap on `|z|`.

This is an implementation of the Booker search architecture with selected
Booker–Sutherland improvements. It is not the authors' complete production
implementation, a measured fastest implementation, or a guarantee of finding
a primitive solution. See [METHOD.md](METHOD.md) for proofs and exact coverage,
[PROVENANCE.md](PROVENANCE.md) for the reused source, and
[validation/README.md](validation/README.md) for the runs performed for this version.

## Quick start

Requirements: Python 3.10 or later, a C++17 compiler supporting `__int128`, GMP
development headers/library, and a 64-bit POSIX environment. There are no Python
package dependencies. On Debian/Ubuntu the packages are `python3`, `g++`,
`libgmp-dev`, and `make`.

From the repository root:

```sh
cd 375/booker-search
python3 search375.py build
python3 -m unittest discover -s tests -v
python3 search375.py search \
  --d-start 1 --d-stop 1000001 --ratio-max 1024 \
  --task-size 250000 --workers 2 --output results/pilot
python3 search375.py verify results/pilot
```

The `search` command also compiles automatically when needed. `CXX` can select
another compiler; it is parsed as an argument list and is never run through a
shell. Source and binary hashes prevent silently reusing a stale executable.

Every numerical argument is an exact decimal integer. Write `1000000000000`,
not `1e12`, so no floating-point rounding changes a bound.

## What region does the native worker cover?

Let `D=|x+y|`. Each completed task covers exactly:

```text
d_start <= D < d_stop
floor(3847*D/1000) <= |z| <= ratio_max*D
|z| <= z_max, if z_max is nonzero
x >= y
(x+y)*z < 0
gcd(x,y,z) = 1, unless --include-imprimitive was explicitly selected
```

`d_stop` is exclusive; the bounds on `|z|` are inclusive. The lower bound is the
exact integer expression shown above, not a floating-point approximation used
in a coverage test. The native engine does not impose an ordering of the three
absolute coordinates. A different choice of the distinguished coordinate may
produce another permutation of a hit; raw logs retain the labelled search
witness, while summaries also count distinct unordered triples.

**An empty completed native run excludes solutions only in this recorded
region.** It does not cover every solution with a given smallest coordinate,
every cube-height box, or all primitive solutions of 375. In particular, small
coordinates and sign patterns outside this region are not silently certified.

To impose an independent cap, add, for example:

```sh
python3 search375.py search \
  --d-start 1 --d-stop 1000001 --ratio-max 65536 --z-max 100000000 \
  --task-size 250000 --workers 2 --output results/capped
```

The result covers the intersection of the gap/ratio region and the `|z|` cap.

## Small full-region reference and positive controls

The reference command enumerates **every** solution with
`d_start <= |x+y| < d_stop`, `|z| <= z_max`, and `x >= y`. It does not apply the
native lower ratio or opposite-sign restriction. It includes repeated
coordinates and the small-coordinate exceptions directly.

```sh
python3 search375.py reference --d-stop 41 --z-max 25 --include-imprimitive
```

Up to permutation this produces `(5,5,5)` and `(-25,20,20)`. Both have gcd 5 and
are excluded by the default primitive mode. The full reference is intentionally
slower and serves as an independent check, not the recommended large search.

For a native positive control:

```sh
python3 search375.py search --d-stop 100 --ratio-max 16 \
  --include-imprimitive --output results/control
```

This includes the labelled triple `(20,-25,20)`. The test suite also recovers
the large known solution for 3 and its nonprimitive scaling for 375; an empty
primitive run is not used as the only correctness test.

## Parallel tasks, deadlines, and resuming

`--workers` is the number of concurrent native processes. `--task-size` divides
the half-open gap interval into disjoint finite pieces. This launcher runs
locally and submits no jobs to an external service. A run supports at most
100,000 task records; use larger tasks or separate runs for larger plans.

`--deadline-seconds N` is a soft budget **per task attempt**, including native
initialization. Zero means no deadline. An interrupted task emits only a prefix
of fully completed gaps. Both SIGINT and SIGTERM request a safe stop; finishing
initialization or the current gap can delay the stop. Pending tasks are not
started after the launcher receives a stop request.

Resume with the same search parameters and output path:

```sh
python3 search375.py search \
  --d-start 1 --d-stop 1000001 --ratio-max 1024 \
  --task-size 250000 --workers 2 --output results/pilot --resume
```

The worker count and per-attempt deadline can change on resume. The region,
task partition, filter settings, source hashes, and binary hash must match.
Resume first verifies every previously committed attempt. A completed run
resumes as a verified no-op.
An exclusive process lock prevents two launchers from writing the same run
directory concurrently; different output directories can run independently.

Only streams ending with a validated terminal record and successful native
process exit are committed to `run.json`. A crash can leave an uncommitted
attempt log; that log is retained but contributes no claimed coverage. Resume
repeats the last uncommitted work. Files are never treated as complete merely
because they exist.

The output directory contains:

| File | Purpose |
| --- | --- |
| `run.json` | Exact options, source/binary hashes, task partition, saved attempts and completed prefixes |
| `task-*/attempt-*.jsonl` | Native start/hit/chunk/end records, with SHA-256 in the manifest |
| `summary.json` | Revalidated coverage, counters and solution counts |
| `hits.jsonl` | Verified labelled hits from committed attempts |

`verify` rechecks hashes, protocol metadata, contiguous coverage, accounting,
and the cube equation/gcd for every hit. It verifies the saved evidence; it is
not an independent rerun of every rejected candidate. The test suite supplies
independent arithmetic and bounded-search checks.

Exit status is `0` for complete coverage of the requested region, `2` for a
valid partial run, and `1` for an error. A complete zero-hit run is still a
successful computation.

## Calibrating a larger search

Here is a finite sample at a larger gap, also used in validation:

```sh
python3 search375.py search \
  --d-start 1000000000000 --d-stop 1000000100000 --ratio-max 65536 \
  --task-size 25000 --workers 2 --output results/high-d-pilot
```

This is an illustrative calibration window, not a statement that the interval
was previously unsearched. Measure on the intended machine before expanding
a campaign. The ratios and lower bounds in these examples do not define a
known frontier for primitive 375.

For controlled implementation comparisons, the launcher accepts
`--no-reciprocity`, `--no-adaptive-sieve`, and `--no-square-sieve`. These options
are recorded in the run. Inverse-free exact tests and the final gcd check still
decide acceptance. Disabling the square sieve can be extremely slow.

The adaptive step is deliberately bounded to one auxiliary prime from the
existing 16-prime set. It chooses by the actual number of admissible residues
and only uses CRT lifting for sufficiently long progressions. The remaining
primes are checked with scalar or 64-candidate bit masks. The modulo-81 filter
and 5-adic root rejection are separate from that adaptive step.

## Arithmetic and resource limits

The native worker and wrapper require:

```text
1 <= d_start < d_stop <= floor(2^63/243)
4 <= ratio_max <= 2^40
0 <= z_max < 2^126
```

An additional checked envelope prevents 128-bit counter overflow. Split a
region into separate invocations if that envelope is exceeded. Cubes,
discriminants and final coordinates use GMP; Python independently checks hits
with arbitrary-precision integers. Counters and large bounds are serialized
as decimal strings.

Arithmetic validity is not an affordability estimate. Every task initializes
a prime sieve through `isqrt(d_stop-1)`, even for a narrow interval. The base
odd-composite table alone uses roughly that limit divided by 16 bytes; prime
lists, factor buckets, working arrays, and parallel workers need more memory.
Large ratios also increase progression work. Choose task sizes to amortize
setup without making checkpoints too infrequent.

## Files and references

- `bs_worker.cpp`: native arithmetic, sieves and streamed coverage.
- `booker_native.py`: compilation and strict worker protocol validation.
- `search375.py`: standalone CLI, parallel tasks, resume and verification.
- `reference_booker.py`: portable full-rectangle reference.
- `tests/`: independent arithmetic, nonempty controls and process tests.

Underlying methods:

1. Andrew R. Booker, [*Cracking the problem with 33*](https://arxiv.org/abs/1903.04284).
2. Andrew R. Booker and Andrew V. Sutherland,
   [*On a question of Mordell*](https://arxiv.org/abs/2007.01209).
3. The [authors' implementation](https://github.com/AndrewVSutherland/SumsOfThreeCubes),
   which supports cube-free targets and cannot simply be invoked unchanged for 375.
