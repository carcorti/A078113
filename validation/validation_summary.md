# Validation Summary

Date: 2026-06-13

## Scope

This summary validates the public GitHub package for the exact formula-free
verification of OEIS A078113 through `10^9`.

The production campaign itself is summarized in:

```text
validation/run_manifest.tsv
validation/campaign_summary.md
```

## Commands Run On The Public Package

From the project workspace root:

```sh
make -C GitHub/src clean
make -C GitHub/src quick-test
make -C GitHub/src sanitize
python3 GitHub/src/a078113_tail_bound.py
GitHub/src/A078113 scan 5242878 15242877 512
make -C GitHub/src clean
```

## Key Outputs

The public runner self-test reported:

```text
self-test=OK prefix_hits=17 post_bfile_hits=4 tail_bound_misses=7 backend=gmp runner=A078113
```

The classify smoke tests checked:

```text
n=2 status=HIT method=two_cycle
n=3 status=MISS method=tail_bound
n=4 status=MISS method=two_cycle
```

The small segment smoke test reported:

```text
segment=[1,2000] max_steps=128 HIT=17 MISS=1983 UNRESOLVED=0
hits_sha256=f9f75bc38d289a498898b95abe2eaac186881021a39d2d4eb79d2dfdeb01c095
```

The empty-hit segment smoke test reported:

```text
segment=[3,5] max_steps=128 HIT=0 MISS=3 UNRESOLVED=0
hits_sha256=e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
```

The sanitizer target completed with `ASAN_OPTIONS=detect_leaks=0` and no
reported AddressSanitizer or UndefinedBehaviorSanitizer finding.

The tail-bound verifier reported:

```text
six_step_tail_bound=OK block_steps=6 constant=10 branches=37 extreme_rays=134
```

The first post-b-file ten-million-candidate scan reported:

```text
scan=[5242878,15242877] max_steps=512 HIT=2 MISS=9999998 UNRESOLVED=0 max_observed_steps=186 max_observed_bits=211 wall_seconds=62.218474 backend=gmp runner=A078113
```

## Data Checks

`data/b078113.txt` was checked as an OEIS b-file:

```text
rows=55
indices=1..55
values=strictly_increasing
final_newline=yes
```

The `(index,value)` pairs in `data/certified_terms.tsv` match
`data/b078113.txt`.

## Production Totals

```text
verified_range          = 1..1000000000
source_terms            = 41
new_certified_terms     = 14
total_terms_to_1e9      = 55
post_bfile_candidates   = 994757123
post_bfile_hits         = 14
post_bfile_misses       = 994757109
post_bfile_unresolved   = 0
max_observed_step       = 233
max_observed_bit_width  = 263
summed_wall_seconds     = 6787.223307
last_certified_term     = a(55)=671088637
next_predicted_term     = a(56)=1207959549
```

## SHA-256 Checksums

```text
c34e0ee0c53041d7be56b69c1a8db01a6be1f4f659fe48842750b77d191422a8  src/A078113.c
4eb37c09c78fd1432377223451830111986e5f2e7f149ffc1d896b02915ab5aa  src/Makefile
64cb4304f2be9f1f717d73d98d7ffc38b46bff7ff1558b1ff89049729969954d  src/a078113_tail_bound.py
199d372b642323c5b4a7608ba888853cfdd5ad9a2f421358cd35908415223959  data/b078113.txt
d71b4914369359d08bb7d480e5906d08bc45e4ad254b7b5bf856f362f0732aee  data/b154117.txt
3506da19efa51a90d95143dc1c529f759cd573bcecbfd4bbb962e0cf02163b78  data/certified_terms.tsv
ec66ba077ab2ebe127562047e8e0ff9a838c87983dea48cf8bc6bc502f1e472f  results/new_terms_to_1e9.tsv
ab002e768811396f7c7caacb6b630f471990eabd73aaddea2ec3e1a3fe63fd35  validation/run_manifest.tsv
bd94498ee70709a1f88e56d42302ab0c2897bca143adacab4195cdaf54e7b859  paper/A078113.tex
06b6f4c2b3f14ab314e417ac0b6c38d54eadcb2b3d2a5a5be432a6fecfc14367  README.md
4725f89e37155a3466215db2f339fd45ac94c988b2e405a04ee3efb0b74b9c19  CITATION.cff
24305cd34eccf748622395400a11581cc9742f56d249ca6b3401f086eab30522  .gitignore
fb11787b9b0cd529420f0889bc7466c88848ed9d3582c7451999033814867f6d  paper/paper_notes.md
```

The checksum of this file is intentionally not listed here, to avoid a
self-referential checksum.
