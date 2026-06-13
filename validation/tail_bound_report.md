# Tail-Bound Certificate Report

The production classifier uses an exact six-step tail-bound certificate for
MISS decisions.  For a recurrence state

```text
x = (u_{k-2}, u_{k-1}, u_k)
V(x) = u_{k-2} + u_{k-1} + u_k
```

the verifier proves, by exact rational arithmetic, that every feasible
six-step sign branch satisfies

```text
block_sum_6 + 10 * V_after <= 10 * V_before.
```

Consequently the future tail after a certified state is bounded by

```text
future_tail <= 10 * (u_{k-2} + u_{k-1} + u_k).
```

In scaled integer form, at step `k`,

```text
S(n) <= (P_k + 10*(4*w_{k-2} + 2*w_{k-1} + w_k)) / 2^(k-1).
```

If the exact interval between the current partial sum and this upper bound
contains no integer, the candidate is certified MISS.

## Verifier Output

The verifier script is `src/a078113_tail_bound.py`.  Its recorded proof output
is:

```text
six_step_tail_bound=OK block_steps=6 constant=10 branches=37 extreme_rays=134
```

The block length 6 and constant 10 are certified parameters.  No optimality or
minimality claim is made for either value.

## Smoke Checks

The verifier and early independent prototypes agreed on the full
classification of `1..2000`:

```text
scan_1_2000: HIT=17 MISS=1983 UNRESOLVED=0
```

The same validation stage also checked `1..10000` with a wider step limit:

```text
scan_1_10000: HIT=22 MISS=9978 UNRESOLVED=0
```

