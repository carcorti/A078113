# A078113 / A154117 Cross-Reference Check

Date: 2026-06-12

## Purpose

This file records the finite local validation of Bill McEachen's OEIS
cross-reference for the odd-indexed terms of A078113.

The files checked were:

```text
data/b078113.txt
data/b154117.txt
```

## Summary

The local A078113 b-file contains 55 indexed values, `a(1)` through `a(55)`.
The local A154117 b-file contains 1001 indexed values, `b(0)` through
`b(1000)`.

Using the OEIS offset of A154117, the check verifies

```text
a(2m-1) = b154117(m)
```

for all `1 <= m <= 28`.

The McEachen recurrence

```text
a(j) = 2*a(j-2) + 3,  j odd > 2
```

was also checked for all odd `j` with `3 <= j <= 55`.

No mismatches were found.

## Results

| Check | Comparisons | Range | Mismatches |
| --- | ---: | --- | ---: |
| Odd-index A078113 vs. A154117 | 28 | `a(1)..a(55)` odd, `b154117(1)..b154117(28)` | 0 |
| McEachen odd recurrence | 27 | odd `j = 3..55` | 0 |
| A154117 b-file vs. generating-function formula | 1001 | `b154117(0)..b154117(1000)` | 0 |

Boundary examples:

```text
a(1)  = 2         = b154117(1)
a(3)  = 7         = b154117(2)
a(55) = 671088637 = b154117(28)
```

This is a finite consistency check, not a proof of the infinite conjecture.
It was not used by the production runner to generate, skip, accept, or reject
any candidate.

