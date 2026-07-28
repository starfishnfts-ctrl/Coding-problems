# Coding-problems

## Dynamic XOR path queries

`solve(n, operations)` processes a timeline of operations on an undirected graph
with `n` nodes:

| Encoding | Meaning |
| --- | --- |
| `{0, u, v, w}` | `ADD`: create/replace the edge `u–v` with weight `w` |
| `{1, u, v}` | `REMOVE`: delete the existing edge `u–v` |
| `{2, u, v, x}` | `QUERY`: is there a walk `u → v` whose edge-weight XOR is `x`? |

Walks may repeat vertices, so as soon as one qualifying walk exists there are
infinitely many; the answer therefore collapses to `1` (achievable) or `0`
(not achievable), matching the sample output in the statement.

### Approach

* Every edge is alive on a half-open time interval; intervals are dropped into a
  **segment tree over the timeline** (`O(log q)` nodes per edge).
* A DFS over that tree applies the edges stored at each node, answers the query
  sitting at each leaf, and **rolls back** on the way out.
* Connectivity uses a **rollback DSU with union by size and no path
  compression**, storing the XOR distance from each node to its root plus, at
  each root, the **linear basis of the component's cycle XORs**.
* A query `(u, v, x)` is `1` iff `u` and `v` share a root and
  `dist(u) ^ dist(v) ^ x` lies in that component's basis.

Complexity: `O((n + q) log q · 60)` time, `O((n + q) · 60)` memory.

## Follow-up: walks of an exact length

`xor_walks::solve_with_length(n, operations)` adds the harder query
`{3, u, v, x, k}`: **how many** walks with exactly `k` edges (`k <= 1e18`) go
from `u` to `v` with edge-weight XOR `x`, modulo `1e9 + 7`. Types `0`, `1` and
`2` keep their meaning; `count_walks(...)` exposes the same computation on a
static edge list.

Counting cannot be done in the XOR domain directly (2^60 values), so the code
works in the **character (Walsh–Hadamard) domain of the component's weight
span**:

* Let `d` be the dimension of the GF(2) span of the component's weights and
  `coord(w)` the coordinates of `w` in a basis of that span. `x` outside the
  span means the answer is `0`.
* For each character `s ∈ {0,1}^d`, build the signed adjacency matrix
  `A_s[i][j] = Σ_edges (-1)^<s, coord(w)>` and take `A_s^k` by repeated
  squaring — this diagonalises the XOR convolution, turning it into `2^d`
  independent walk counts.
* Invert the transform:
  `answer = 2^-d · Σ_s (-1)^<s, coord(x)> · (A_s^k)[u][v] (mod 1e9+7)`.

Cost is `O(2^d · c^3 · log k)` for a component of size `c`, which is exact but
exponential in `d`; `max_work` caps `2^d · c^3` and the call throws
`std::runtime_error` instead of hanging on an instance that is too large. No
polynomial algorithm is known for the general case, so this is the honest
trade-off rather than a claim of full-constraint scalability.

### Layout

```
include/xor_paths.h   XorBasis, RollbackXorDsu, solve (indicator queries)
src/xor_paths.cpp     segment tree over time + rollback DSU
include/xor_walks.h   Matrix, CoordinateBasis, count_walks, solve_with_length
src/xor_walks.cpp     character transform + matrix exponentiation
tests/                unit tests, brute-force references, tiny test framework
```

### Build and test

```bash
make test      # build and run the unit tests
make coverage  # gcov line coverage for src/ and include/
```
