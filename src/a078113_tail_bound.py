#!/usr/bin/env python3
"""Rational verifier for the A078113 six-step tail bound.

The bound used by the classifiers is:

    future_tail_after_k <= 10 * (u_{k-2} + u_{k-1} + u_k).

It follows from the six-step inequality

    block_sum_6 + 10 * V_after_6 <= 10 * V_before,

checked on every feasible sign branch of the homogeneous recurrence.  This
script verifies that inequality exactly over the relevant polyhedral cones.
"""

from __future__ import annotations

from fractions import Fraction
from itertools import combinations, product


Vector = tuple[Fraction, Fraction, Fraction]
BLOCK_STEPS = 6
TAIL_CONSTANT = Fraction(10)


def add(x: Vector, y: Vector) -> Vector:
    return tuple(a + b for a, b in zip(x, y))  # type: ignore[return-value]


def sub(x: Vector, y: Vector) -> Vector:
    return tuple(a - b for a, b in zip(x, y))  # type: ignore[return-value]


def mul(c: Fraction, x: Vector) -> Vector:
    return tuple(c * a for a in x)  # type: ignore[return-value]


def neg(x: Vector) -> Vector:
    return mul(Fraction(-1), x)


def dot(x: Vector, y: Vector) -> Fraction:
    return sum(a * b for a, b in zip(x, y))


def cross(x: Vector, y: Vector) -> Vector:
    return (
        x[1] * y[2] - x[2] * y[1],
        x[2] * y[0] - x[0] * y[2],
        x[0] * y[1] - x[1] * y[0],
    )


def is_zero(x: Vector) -> bool:
    return all(a == 0 for a in x)


def branch_data(pattern: tuple[int, ...]) -> tuple[list[Vector], list[Vector], Vector]:
    state: list[Vector] = [
        (Fraction(1), Fraction(0), Fraction(0)),
        (Fraction(0), Fraction(1), Fraction(0)),
        (Fraction(0), Fraction(0), Fraction(1)),
    ]
    constraints = list(state)
    block_sum = (Fraction(0), Fraction(0), Fraction(0))

    for sign in pattern:
        raw = sub(sub(mul(Fraction(2), state[2]), state[1]), state[0])
        if sign > 0:
            constraints.append(raw)
            next_term = mul(Fraction(1, 2), raw)
        else:
            constraints.append(neg(raw))
            next_term = mul(Fraction(-1, 2), raw)
        block_sum = add(block_sum, next_term)
        state = [state[1], state[2], next_term]

    return constraints, state, block_sum


def same_ray(x: Vector, y: Vector) -> bool:
    pivot = None
    for i, value in enumerate(x):
        if value != 0 or y[i] != 0:
            pivot = i
            break
    if pivot is None:
        return True
    if x[pivot] == 0 or y[pivot] == 0:
        return False
    return all(x[i] * y[pivot] == y[i] * x[pivot] for i in range(3))


def extreme_rays(constraints: list[Vector]) -> list[Vector]:
    rays: list[Vector] = []
    for left, right in combinations(constraints, 2):
        ray = cross(left, right)
        if is_zero(ray):
            continue
        for candidate in (ray, neg(ray)):
            if all(dot(constraint, candidate) >= 0 for constraint in constraints):
                if not any(same_ray(candidate, old) for old in rays):
                    rays.append(candidate)
                break
    return rays


def verify() -> tuple[bool, int, int]:
    checked_branches = 0
    checked_rays = 0
    initial_sum = (Fraction(1), Fraction(1), Fraction(1))

    for pattern in product((1, -1), repeat=BLOCK_STEPS):
        constraints, state, block_sum = branch_data(pattern)
        rays = extreme_rays(constraints)
        if not rays:
            continue
        checked_branches += 1
        final_sum = add(add(state[0], state[1]), state[2])
        certificate = sub(mul(TAIL_CONSTANT, sub(initial_sum, final_sum)), block_sum)
        for ray in rays:
            checked_rays += 1
            if dot(certificate, ray) < 0:
                return False, checked_branches, checked_rays

    return True, checked_branches, checked_rays


def main() -> int:
    ok, branches, rays = verify()
    print(
        f"six_step_tail_bound={'OK' if ok else 'FAIL'} "
        f"block_steps={BLOCK_STEPS} constant={TAIL_CONSTANT} "
        f"branches={branches} extreme_rays={rays}"
    )
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
