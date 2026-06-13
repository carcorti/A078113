# A078113

Exact formula-free verification of OEIS sequence A078113 up to `10^9`.

OEIS A078113 consists of the positive integers `n` for which the infinite sum
associated with

```text
u(1)=u(2)=1, u(3)=n,
u(k)=(1/2)*|2*u(k-1)-u(k-2)-u(k-3)|  for k >= 4
```

is an integer.

This repository records an exhaustive exact computation for

```text
1 <= n <= 1000000000
```

using the defining recurrence, not the conjectural Barker recurrence or closed
form as a generator or acceptance criterion.

The result is finite computational evidence for the OEIS conjectures. It is not
a proof of the infinite Barker or McEachen conjectures.

## Main result

The local OEIS source snapshot used for this project contained 41 terms through

```text
a(41)=5242877
```

The production campaign certified 14 additional terms:

```text
a(42)=9437181
a(43)=10485757
a(44)=18874365
a(45)=20971517
a(46)=37748733
a(47)=41943037
a(48)=75497469
a(49)=83886077
a(50)=150994941
a(51)=167772157
a(52)=301989885
a(53)=335544317
a(54)=603979773
a(55)=671088637
```

Thus `data/b078113.txt` contains 55 certified terms through `10^9`.

The next value predicted by the OEIS/Barker recurrence is

```text
a(56)=1207959549
```

which lies above the verified range.

## Repository contents

```text
src/
  A078113.c                 C17 GMP segmented runner
  Makefile                  build, smoke-test, and sanitizer targets
  a078113_tail_bound.py     exact rational verifier for the six-step tail bound

data/
  b078113.txt               proposed OEIS b-file through a(55)
  b154117.txt               local A154117 b-file used for the odd-index cross-check
  certified_terms.tsv       source/certification table for all 55 terms

results/
  new_terms_to_1e9.tsv      14 newly certified terms above the local OEIS b-file

validation/
  run_manifest.tsv          seven production segment summaries
  campaign_summary.md       cumulative production result
  tail_bound_report.md      tail-bound certificate summary
  a154117_crosscheck.md     McEachen/A154117 finite cross-check
  live_oeis_check_2026-06-12.md
  validation_notes.md
  validation_summary.md

paper/
  A078113.tex               accompanying paper source
  paper_notes.md            paper-related notes
```

If `paper/A078113.pdf` is added before publication, it should be kept under the
same stable public filename.

## Build

From the repository root:

```sh
make -C src
```

The build requires:

```text
C17 compiler
GMP development headers/libraries
make
python3
```

## Smoke tests and validation commands

Run the quick C test:

```sh
make -C src quick-test
```

Run the sanitizer target:

```sh
make -C src sanitize
```

Run the exact rational verifier for the six-step tail bound:

```sh
python3 src/a078113_tail_bound.py
```

The default full test also scans the first post-b-file ten-million-candidate
window:

```sh
make -C src test
```

## Production command format

The production campaign was run as seven independent single-writer segments
with `max_steps=512`.

To reproduce a segment:

```sh
src/A078113 segment START END 512 output_dir --force
```

The public manifest in `validation/run_manifest.tsv` records the exact seven
inclusive intervals, hit counts, MISS counts, zero UNRESOLVED counts, maximum
observed steps, maximum observed bit widths, wall times, completion timestamps,
and SHA-256 checksums of the hit files.

## Method

Each candidate `n` in the verified interval was evaluated from the defining
absolute-value recurrence using exact integer arithmetic with a GMP backend.

The computation did not use the conjectural Barker recurrence or a closed form
to generate or accept terms.

Candidates were classified as:

```text
HIT
MISS
UNRESOLVED
```

A `HIT` is certified by an exact two-cycle tail certificate. A `MISS` is
certified either by the same two-cycle closure with non-integral total sum or
by an exact tail-bound interval excluding all integers.

No unresolved candidates occurred in the production campaign.

## Data formats

`data/b078113.txt` is an OEIS-style b-file with no header:

```text
index value
```

`data/certified_terms.tsv` has columns:

```text
index value source certificate_step max_bits
```

`results/new_terms_to_1e9.tsv` has columns:

```text
index value certificate_method certificate_step max_bits
```

`validation/run_manifest.tsv` has columns:

```text
segment start end max_steps runner backend hit_count miss_count
unresolved_count max_observed_steps max_observed_bits wall_seconds
hits_sha256 completed_at_utc
```

## Reproducibility

The repository contains the source code, certified term tables, selected
validation reports, selected campaign summaries, and the accompanying paper.

The principal reproducibility artifacts are:

```text
src/A078113.c
src/Makefile
src/a078113_tail_bound.py
data/b078113.txt
data/b154117.txt
data/certified_terms.tsv
results/new_terms_to_1e9.tsv
validation/run_manifest.tsv
validation/campaign_summary.md
validation/tail_bound_report.md
validation/a154117_crosscheck.md
validation/validation_summary.md
paper/A078113.tex
```

## Paper

The accompanying paper source is:

```text
paper/A078113.tex
```

The paper documents the computational method, certification criteria,
validation strategy, and certified extension of OEIS A078113 through `10^9`.

## License

This project is distributed under the MIT License.

See `LICENSE`.

## Citation

Please cite this repository using `CITATION.cff`.

`CITATION.cff` currently contains a commented Zenodo DOI placeholder:

```text
10.5281/zenodo.xxxxxxxx
```

Replace this placeholder with the real Zenodo DOI only after Zenodo has archived
the first GitHub release. Then update `README.md`, `CITATION.cff`, and the paper
if appropriate.
