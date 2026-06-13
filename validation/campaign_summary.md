# A078113 Campaign Summary Through 10^9

Date: 2026-06-12

## Scope

This report records the production campaign for the exact, formula-free
verification of OEIS A078113 over

```text
1 <= n <= 1000000000
```

The pre-existing OEIS b-file snapshot contained 41 terms, ending at
`a(41)=5242877`.  The production campaign covered the post-b-file interval

```text
5242878 <= n <= 1000000000
```

with `max_steps = 512` and GMP exact integer arithmetic.

## Segment Results

| Segment | Range | HIT | MISS | UNRESOLVED | max_steps_seen | max_bits_seen | wall_seconds | hits_sha256 |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| 001 | 5242878..105242877 | 8 | 99999992 | 0 | 210 | 237 | 636.168367 | `1863d067d3e717911f0a119b6f2ece00da25f097ae046e18ca651bd5965a76a7` |
| 002 | 105242878..205242877 | 2 | 99999998 | 0 | 208 | 237 | 669.249908 | `ffe51392b0abb47a50cf38571fe0cda798569f227410b607f1b32b2fb4cb7f5e` |
| 003 | 205242878..305242877 | 1 | 99999999 | 0 | 225 | 255 | 678.291858 | `092241483bf2ba66b89f17464020b118807d2c3d87b01acc383c065e378594d4` |
| 004 | 305242878..405242877 | 1 | 99999999 | 0 | 217 | 247 | 657.402411 | `dfcf7f09c9856dc7e4884c042021839067633b44ffbd2582756b7cef9725781b` |
| 005 | 405242878..505242877 | 0 | 100000000 | 0 | 233 | 263 | 709.558158 | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| 006 | 505242878..605242877 | 1 | 99999999 | 0 | 227 | 258 | 669.441414 | `d0919e245d02d813a71e72bb4b4bbaa75e9220dfb817a578bee1960672797c88` |
| 007 | 605242878..1000000000 | 1 | 394757122 | 0 | 230 | 261 | 2767.111191 | `b7c8d689a8e3439e2a511d82e29f2e2a8a20d49e39dad0e13acce9b396823c57` |

## Cumulative Totals

```text
post_bfile_range       = 5242878..1000000000
post_bfile_candidates  = 994757123
HIT                    = 14
MISS                   = 994757109
UNRESOLVED             = 0
known_source_terms     = 41
certified_new_terms    = 14
total_terms_to_1e9     = 55
```

## New Terms Certified Above the OEIS b-file

```text
a(42) = 9437181
a(43) = 10485757
a(44) = 18874365
a(45) = 20971517
a(46) = 37748733
a(47) = 41943037
a(48) = 75497469
a(49) = 83886077
a(50) = 150994941
a(51) = 167772157
a(52) = 301989885
a(53) = 335544317
a(54) = 603979773
a(55) = 671088637
```

The next value predicted by the Barker recurrence is

```text
a(56) = 1207959549
```

which lies above `10^9`.

## Interpretation

The campaign provides a finite exact computational verification.  It does not
prove the infinite Barker or McEachen conjectures.

