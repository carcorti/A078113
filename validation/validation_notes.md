# Validation Notes

The production campaign used exact GMP integer arithmetic and classified each
candidate as `HIT`, `MISS`, or `UNRESOLVED`.

Accepted production segments must satisfy:

```text
UNRESOLVED = 0
```

The seven accepted production segments are summarized in
`validation/run_manifest.tsv`.  The manifest records inclusive ranges,
candidate counts by status, maximum observed certificate step, maximum observed
GMP bit width, wall time, completion timestamp, and SHA-256 checksum of each
hit file.

Raw terminal logs are not required for reproduction.  The archival materials
are the source code, b-files, certified-term tables, segment manifest,
validation summaries, paper, and the tail-bound verifier.

The public package does not include all local scratch build directories or
intermediate development binaries.  They can be regenerated from `src/`.

The tail-bound proof artifact is `src/a078113_tail_bound.py`.  Its expected
summary line is:

```text
six_step_tail_bound=OK block_steps=6 constant=10 branches=37 extreme_rays=134
```

