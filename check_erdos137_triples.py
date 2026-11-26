from collections import Counter
from math import isqrt
from pathlib import Path
from subprocess import check_output
import sys

DIRECTORY = Path(__file__).resolve().parent
GENERATOR = DIRECTORY / "erdos137_triples"
WHEEL_PRIMES = (3, 5, 7, 11, 13, 17, 19, 23, 29)


def primes_through(n):
    primes = []
    for x in range(2, n + 1):
        if all(x % p != 0 for p in primes if p * p <= x):
            primes.append(x)
    return primes


def check_small(bound):
    primes = primes_through(isqrt(bound))

    def factor(x):
        factors = Counter()
        for p in primes:
            if p * p > x:
                break
            while x % p == 0:
                x //= p
                factors[p] += 1
        if x > 1:
            factors[x] += 1
        return factors

    factors = [Counter()] + [factor(x) for x in range(1, bound + 1)]
    expected = {mode: set() for mode in ("--check", "--check-wheel")}
    products = {}
    for c in range(2, bound):
        parts = factors[c - 1 : c + 2]
        # Add the exponents of every prime, even if more than one member has it.
        product = parts[0] + parts[1] + parts[2]
        products[c] = product
        odd_ok = all(e != 1 for p, e in product.items() if p != 2)
        hit = 1 not in product.values()
        if hit or odd_ok:
            row = "hit" if hit else "fails_at_2"
            for rows in expected.values():
                rows.add(f"{row} {c - 1} {c} {c + 1}")
        assert (product[2] >= 2) == (c % 4 != 2)
        for role, f in enumerate(parts):
            if all(e != 1 for p, e in f.items() if p != 2):
                row = f"role {role} {c}"
                expected["--check"].add(row)
                if all(product[p] != 1 for p in WHEEL_PRIMES):
                    expected["--check-wheel"].add(row)
    for mode, rows in expected.items():
        for step in (17, 401):
            lines = check_output([GENERATOR, str(bound), str(step), "1", mode],
                                 text=True).splitlines()
            actual = set(lines[:-1])
            assert len(actual) == len(lines) - 1
            assert actual == rows, (mode, step, sorted(actual ^ rows)[:12])
            print(mode, "step=" + str(step), lines[-1])
    # Identical odd prime data with opposite verdicts at 2.
    assert products[2] == {2: 1, 3: 1}  # 1, 2, 3
    assert products[3] == {2: 3, 3: 1}  # 2, 3, 4
    # The odd endpoints of (25,26,27) are powerful but the 2-test fails.
    assert factors[25] == {5: 2} and factors[27] == {3: 3}
    assert products[26][2] == 1 and products[26][13] == 1
    # The 2 that occurs once in 10 is rescued by 8 in (8,9,10).
    assert factors[10][2] == 1 and products[9][2] == 4
    assert products[9][5] == 1
    # Odd-even-odd with a multiple of four in the middle.
    assert products[8][2] == 3
    print(f"Verified every position and both final verdicts for all {bound-2} triples.")


def check_generation_count(bound, step, reported=None):
    # Compute the cube-root bound via binary search with exact Python integers.
    lo, hi = 0, 1 << 22
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if mid**3 <= bound:
            lo = mid
        else:
            hi = mid
    limit = lo
    squarefree = bytearray(b"\x01") * (limit + 1)
    for p in primes_through(isqrt(limit)):
        if p == 2:
            continue
        k = p * p
        squarefree[k::k] = bytes(limit // k)
    unique = 0
    for b in range(1, limit + 1, 2):
        if squarefree[b]:
            scaled = bound // (b**3)
            while scaled:
                unique += (isqrt(scaled) + 1) // 2
                scaled >>= 1
    boundaries = [x * x for x in range(step, isqrt(bound - 2) + 1, step)]
    # Neighbouring segments both generate x = r² and x = r²+1.
    # The square always passes. Check the other value with GNU factor.
    rows = ""
    if boundaries:
        rows = check_output(["factor", *(str(x + 1) for x in boundaries)], text=True)
    assert len(rows.splitlines()) == len(boundaries)
    duplicate_neighbours = 0
    for row in rows.splitlines():
        factors = Counter(map(int, row.split(":")[1].split()))
        duplicate_neighbours += all(e != 1 for p, e in factors.items() if p != 2)
    with_overlap = unique + len(boundaries) + duplicate_neighbours
    if reported is not None:
        assert with_overlap == reported, (with_overlap, reported)
    print(f"unique_values={unique} duplicate_squares={len(boundaries)} "
          f"duplicate_neighbours={duplicate_neighbours} generated_with_overlap={with_overlap}")


if __name__ == "__main__":
    if len(sys.argv) in (4, 5) and sys.argv[1] == "--count":
        check_generation_count(*map(int, sys.argv[2:]))
    elif len(sys.argv) == 1:
        check_small(200000)
    else:
        raise SystemExit("Usage: check_erdos137_triples.py [--count ENDPOINT ROOT_STEP [REPORTED]]")
