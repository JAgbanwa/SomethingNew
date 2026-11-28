# Validation performed on 28 November 2026

The final package passed **28 tests**: six independent arithmetic tests,
eighteen native arithmetic/protocol tests, and four CLI/process tests.
The complete output is in [tests.txt](tests.txt).

Version `1.0.1-booker375` also checks the case where an absolute coordinate cap
lies below an entire gap's lower bound. The worker counts its already computed
cube roots and reports zero candidates, preserving valid completion accounting.
Both archived pilots below were rerun with this version.

The checks include direct modular-root enumeration through 3125, local
primitive witnesses with `v5(d)=3,4,5`, independent modulo-81 calculations,
native/reference/coordinate-search agreement, filter on/off comparisons,
inclusive cap endpoints, and nonempty positive controls. The known large
solution for 3 and its imprimitive scaling for 375 are recovered exactly.
Process checks exercise deadlines, SIGINT, a real SIGKILL followed by resume,
parallel task partitions, changed-log rejection, and exclusive output locking.

## Completed primitive pilots

Both runs used two local workers and the final source fingerprints recorded
in their manifests. The native region in each case is
`floor(3847*d/1000) <= |z| <= ratio_max*d`, with `x>=y`, `(x+y)*z<0`,
and gcd one. Gap bounds are half-open. No additional absolute `z` cap was used.

| Quantity | Small-gap pilot | Large-gap sample |
| --- | ---: | ---: |
| `d_start` | 1 | 1,000,000,000,000 |
| `d_stop` | 1,000,001 | 1,000,000,100,000 |
| `ratio_max` | 1,024 | 65,536 |
| Task size | 250,000 | 25,000 |
| Gaps completed | 1,000,000 | 100,000 |
| Candidate progression entries after basic restrictions | 4,323,856 | 28,128,248 |
| Root classes rejected by the exact 5-adic test | 19,120 | 2,105 |
| Classes using adaptive auxiliary CRT | 0 | 46,103 |
| Candidates retained by auxiliary CRT in lifted classes | 0 | 10,707,884 |
| Final exact square checks | 118 | 900 |
| Primitive solutions found | 0 | 0 |

The first run has short progressions, so the adaptive length threshold correctly
chooses not to build an auxiliary CRT wheel. The second run exercises that path.
The candidate counters describe this implementation's stages, not the number of
all integer triples in a coordinate box.

Reproduce the searches:

```sh
python3 search375.py search --d-start 1 --d-stop 1000001 --ratio-max 1024 \
  --task-size 250000 --workers 2 --output results/pilot
python3 search375.py search --d-start 1000000000000 --d-stop 1000000100000 \
  --ratio-max 65536 --task-size 25000 --workers 2 --output results/high-d-pilot
```

The archived manifests, summaries and all eight validated task streams are in
[`pilot/`](pilot/) and [`high-d-pilot/`](high-d-pilot/). Verify them without
rerunning the searches:

```sh
python3 search375.py verify validation/pilot
python3 search375.py verify validation/high-d-pilot
```

Both archived runs were replayed after copying, and their recorded source hashes
were checked against the delivered modules. The empty `hits.jsonl` files are
intentional. A successful negative run establishes coverage only in its saved
finite region; it does not establish a new frontier, a fastest implementation,
or nonexistence of primitive solutions for 375. Elapsed times in the logs are
local observations, not portable performance estimates.
