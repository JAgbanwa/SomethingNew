# Source provenance

This package was prepared on 28 November 2026 for a dedicated primitive search
at `k=375` in `JAgbanwa/SomethingNew`.

The native worker, Python protocol wrapper, portable reference and initial
native tests were based on these files at repository commit
[`2020d3092f81f819dd8d70c11382743cf64d6992`](https://github.com/JAgbanwa/SomethingNew/tree/2020d3092f81f819dd8d70c11382743cf64d6992/375/Algorithm%20II):

| New file | Upstream file in `375/Algorithm II/` |
| --- | --- |
| `bs_worker.cpp` | `bs_worker.cpp` |
| `booker_native.py` | `booker_native.py` |
| `reference_booker.py` | `booker_sutherland.py` |
| `tests/test_native.py` | `tests/test_booker_native.py` |

The upstream native worker records its earlier derivation from this repository's
`375/gap-search/src/gap_worker.cpp`, version 1.2.0, and the CE114 gap worker.
This package retains that source history and builds on the existing arithmetic.
The original folders are preserved.

New native behavior includes the modulo-81 specialization for +/-375, early
exact 5-adic root-class rejection, a bounded adaptive auxiliary-prime CRT sieve,
an independent absolute `z` cap, and revised integer bounds. The package adds
a direct fixed-375 CLI, parallel local task management, exact stream replay,
saved-run verification, additional mathematical and process tests, and the
documentation and validation records here.

The portable reference intentionally does not share the new modulo-81 or
adaptive-CRT implementation, so it remains useful for independent comparisons.
Its scope is documented separately from the native gap/ratio region.

The algorithmic references are Booker's *Cracking the problem with 33*
(https://arxiv.org/abs/1903.04284) and Booker–Sutherland's *On a question of
Mordell* (https://arxiv.org/abs/2007.01209). The published public implementation
assumes cube-free targets. This package is an adaptation for 375 and does not
claim to be that implementation or to reproduce all its optimizations.

Each completed run saves SHA-256 fingerprints for its four source modules and
its compiled worker. The validation records identify the exact files used in
the archived runs. Timings from this environment are not a throughput promise
for another machine.
