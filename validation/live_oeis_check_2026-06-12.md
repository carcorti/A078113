# A078113 / A154117 Live OEIS Check

Date: 2026-06-12

## Sources Checked

- `https://oeis.org/A078113`
- `https://oeis.org/A154117`

## A078113

The live OEIS page for A078113 still listed 41 sequence terms, ending at:

```text
a(41) = 5242877
```

The page still recorded:

- the defining recurrence with `u(1)=u(2)=1`, `u(3)=n`, and
  `u(k)=(1/2)|2u(k-1)-u(k-2)-u(k-3)|`;
- Colin Barker's conjectural closed form, recurrence, and generating function;
- Bill McEachen's odd-index conjecture
  `a(n) = 2*a(n-2) + 3, n odd>2 = A154117((n+1)/2)`;
- creator B. Cloitre, Dec. 04, 2002;
- extensions by C. Barker, Aug. 14, 2013, and B. McEachen, Jun. 21, 2025;
- keyword `nonn,more`;
- live-page last-modified line: May 5, 2026.

No conflict was found with the 41-term source snapshot used in the manuscript.

## A154117

The live OEIS page for A154117 confirmed:

- definition: expansion of `(1 - x + 3*x^2)/((1-x)*(1-2*x))`;
- offset `0,2`;
- formula `a(n) = 5*2^(n-1) - 3` for `n >= 1`;
- creator V. J. S. Orlovsky, Dec. 15, 2008;
- `a(0)` added by Philippe Deleham, Jan. 05, 2009.

No conflict was found with the local `data/b154117.txt` cross-reference check.

## Interpretation

This live check supports the manuscript's statement that the 14 terms certified
by the A078113 computation are above the live OEIS A078113 b-file as of
2026-06-12.

