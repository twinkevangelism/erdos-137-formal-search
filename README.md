# Powerful products of three consecutive integers in Erdős Problem 137

The exhaustive search found zero powerful products of exactly three consecutive positive
integers with largest member at most **18,446,744,073,709,551,615** ($2^{64}-1$).
The four-thread C++ run took **406.762 seconds**. [Erdős Problem 137](https://www.erdosproblems.com/137)

## Mathematical criterion

An integer is powerful if every prime dividing it has exponent at least two.
For a triple $(c-1,c,c+1)$, an odd prime can divide at most one member, since
a common prime divisor would divide a difference of 1 or 2. Thus the product
meets the odd-prime condition exactly when each member's odd part is powerful,
with 1 counted as powerful.

If $c$ is odd, both endpoints are even and exactly one is divisible by 4. The
product has at least three factors of 2. If $c$ is even, only $c$ contributes
factors of 2, so the product has enough exactly when $4\mid c$. Together, the
two conditions are that all three odd parts are powerful and $c\bmod 4\ne 2$.

## Lean 4 theorem

The public theorem `Erdos137.powerful_triple_iff` in
`FormalConjectures/ErdosProblems/137.lean` is tagged `@[category API, AMS 11]`.
It proves the equivalence for $n,n+1,n+2$ with $n>0$. The notation
`ordCompl[2] n` means the odd part of $n$.

```lean
@[category API, AMS 11]
theorem powerful_triple_iff {n : ℕ} (hn : 0 < n) :
    (n * (n + 1) * (n + 2)).Powerful ↔
      (ordCompl[2] n).Powerful ∧ (ordCompl[2] (n + 1)).Powerful ∧
      (ordCompl[2] (n + 2)).Powerful ∧ (n + 1) % 4 ≠ 2
```

From the local Formal Conjectures checkout containing the theorem, build the
file and check the exported declaration from a separate Lean file.

```bash
cd ~/projects/formal-conjectures
lake build FormalConjectures/ErdosProblems/137.lean
axioms_check=$(mktemp --suffix=.lean)
cat > "$axioms_check" <<'LEAN'
import FormalConjectures.ErdosProblems.«137»

#check Erdos137.powerful_triple_iff
#print axioms Erdos137.powerful_triple_iff
LEAN
lake env lean "$axioms_check"
```

The axiom report lists `propext`, `Classical.choice`, and `Quot.sound`.
Lean verifies the equivalence. The C++ search establishes the finite bound.

## Exhaustive enumeration

Every integer with a powerful odd part has a unique form $2^e a^2b^3$, where
$e\ge 0$, $a,b$ are positive odd integers, and $b$ is squarefree. For each
odd prime with an odd exponent, put one copy in $b$. The exponent is at least
three, and subtracting three leaves an even exponent for the square $a^2$.
Every number of this form has a powerful odd part.

[The generator](erdos137_triples.cpp) enumerates all such values through the
inclusive bound $B$. Each generated value can certify one of the three positions
for a center. The program filters positions using the odd primes through 29,
rejecting only triples where one of those primes occurs to exponent one. A valid
triple survives every filter and its center appears in all three position lists.
The program intersects those lists with one neighbor on each side of every
block of centers. It applies the parity criterion to every triple that passes
the odd-prime tests.

A **candidate** is a distinct center in $[2,B-1]$ whose odd part is powerful,
whose residue modulo 4 passes the factor-of-2 test, and whose triple passes the
small-prime filters. The full run recorded the following counts.

| Quantity | Count |
| --- | ---: |
| Distinct generated values before filtering | 11,767,446,512 |
| Generations including block overlaps | 11,767,447,048 |
| Candidate centers | 1,427,438,430 |
| Triples passing every odd-prime test | 0 |
| Powerful triple products | 0 |

The [trial-division checker](check_erdos137_triples.py) tests every position and
verdict through endpoint 200,000, with and without the small-prime filters and
with two block sizes. For example, $(1,2,3)$ gives $2\cdot3$ and fails at 2.
The triple $(2,3,4)$ gives $2^3\cdot3$ and passes at 2. Both fail at 3.
The checker also independently counts the generated values and block overlaps
at the full endpoint.

## Reproduce the search

The original run used GCC 14.2 with C++20, Python 3, and GNU `factor` for the
independent overlap count. The second argument to the generator controls the
spacing of the block boundaries in square-root coordinates. The third argument
is the thread count.

```bash
set -euo pipefail
cd ~/projects/erdos137-verified
g++ -std=c++20 -O3 -Wall -Wextra -Wpedantic -pthread \
  erdos137_triples.cpp -o erdos137_triples
python3 check_erdos137_triples.py

for bound in 1000000000000 100000000000000 10000000000000000; do
  ./erdos137_triples "$bound" 8000000 1
done

./erdos137_triples 18446744073709551615 8000000 4 \
  2>&1 | tee /tmp/erdos137-reproduced-u64.log
python3 check_erdos137_triples.py --count 18446744073709551615 8000000 11767447048
```

The full run should report `blocks=537`, `generated_with_overlap=11767447048`,
`candidates=1427438430`, `fails_at_2=0`, and `hits=0`. Elapsed time varies by
machine. The original output is archived in [erdos137_triples_u64.log](erdos137_triples_u64.log).

The archive also includes [the earlier all-length search](erdos137.cpp) and
[the upper-bound diagnostic driver](erdos137_triples_top.cpp).
