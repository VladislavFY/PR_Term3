# Minimum Enclosing Circle — deterministic Megiddo prune-and-search

C++17 project. The main solver implements a deterministic prune-and-search
construction for the minimum enclosing circle, based on Megiddo's approach:

1. Pair the points and construct perpendicular bisectors.
2. Select medians in deterministic linear time (BFPRT / median of medians).
3. Solve the auxiliary minimum enclosing circle problem with its center
   restricted to a line, using one-dimensional prune-and-search.
4. Determine the half-planes containing the optimal center, and eliminate
   a provably dominated point from each eligible pair.
5. Repeat until the number of remaining points does not exceed
   `BRUTE_FORCE_LIMIT`. Then enumerate circles defined by 1, 2 or 3 points.

The implementation uses direction buckets and a bounded feasible polygon
(the center lies in the convex hull, hence in the bounding rectangle of the
remaining points) to make dominance tests easier to implement.

## Files

- `Megiddo.h` — `Point`, `Circle`, `Megiddo` declarations; configurable threshold.
- `Megiddo.cpp` — geometry, deterministic selection and prune-and-search.
- `points.txt` — sample file containing 5 points.
- `test.cpp` — input menu, validation, output and automated tests (one `main`).
- `Makefile` — build commands in the same style as the CIntN tasks.

No inheritance, smart pointers or manual `new` / `delete` are needed.
`std::vector` owns the arrays. Coordinates and geometric calculations use
`long double`.

## Build and run

With g++ (default language standard must support the source code):

```sh
make
./a.out
```

Without `make`:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic test.cpp Megiddo.cpp -o a.out
./a.out
```

On macOS using Clang:

```sh
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic test.cpp Megiddo.cpp -o a.out
./a.out
```

## Modes

```text
0 - Exit
1 - Read from file (points.txt)
2 - Read from terminal
3 - Generate random points
```

- Mode 1 reads `points.txt` from **the current working directory**.
- Mode 2 asks for point count, then one pair `x y` per line.
- Mode 3 asks for point count and generates integer-coordinate points
  independently, with both coordinates uniformly sampled in [-1000, 1000].
- A wrong mode returns to the menu; invalid input or a missing file reports
  an error without invoking the solver.
- End of input (Ctrl+D on Unix-like systems) also exits the menu.

### points.txt format

```text
5
0 0
4 0
4 3
0 3
2 1
```

The first line must be an integer count N. Exactly N following lines must
each contain **two** real numbers separated by whitespace. Extra nonempty
lines, missing numbers, extra tokens and non-finite coordinates are rejected.
Blank lines are allowed only *after* the last point. Each coordinate must be
between -1e9 and +1e9; N must be between 1 and 200000.

## Change the direct-solver threshold

Edit this block in `Megiddo.h`:

```cpp
#ifndef BRUTE_FORCE_LIMIT
#define BRUTE_FORCE_LIMIT 64
#endif
```

Or override at compile time:

```sh
g++ -std=c++17 -O2 -DBRUTE_FORCE_LIMIT=24 test.cpp Megiddo.cpp -o a.out
```

The minimum accepted value is 3. Keeping this value moderate (e.g. 16–64)
is recommended: the direct enumeration checks O(k^4) operations for k
remaining points, but k is a **fixed compile-time threshold** and does not
grow with input size n.

## Output

Center coordinates, radius, number of prune iterations and number of
remaining points are printed.

When the floating-point geometric decisions fail or the candidate fails
containment verification, the implementation switches to an explicit,
deterministic incremental backup algorithm. In that case, it prints:

```text
Warning: numerical fallback used; worst-case O(n) guarantee does not apply.
```

This is intentional. The **mathematical** Megiddo algorithm has worst-case
O(n) time under exact real arithmetic, but this implementation uses finite-
precision numbers and a safety fallback, whose worst-case running time is
O(n^3). The software must therefore **not** be presented as an unconditionally
worst-case-O(n) implementation for all floating-point inputs. Small-radius
circles with very large input coordinates are handled more robustly by
translating the origin before geometry calculations.

## Tests

```sh
make
./a.out --test
```

Run `./a.out --test` to run the tests without opening the interactive menu.

The test suite includes 4,400 datasets across uniform random, collinear,
repeated, grid, large-coordinate, co-circular and other configurations. Every
result is compared against a separate incremental implementation; cases of
24 points or less are additionally checked against full enumeration.

All 4,400 tests passed during preparation; the numerical fallback was used
in 5 of them. These tests are useful but do not constitute a formal proof of
correctness of all degenerate floating-point inputs.

## Source for algorithmic structure

M. De, S. C. Nandy, S. Roy, *Minimum Enclosing Circle with Few Extra
Variables*, FSTTCS 2012, Section 2 (Megiddo's algorithm):
https://drops.dagstuhl.de/storage/00lipics/lipics-vol018-fsttcs2012/LIPIcs.FSTTCS.2012.510/LIPIcs.FSTTCS.2012.510.pdf

N. Megiddo, *Linear-Time Algorithms for Linear Programming in R^3 and
Related Problems*, SIAM Journal on Computing 12(4), 1983.
