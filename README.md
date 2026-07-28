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

### Layout

```
include/xor_paths.h   public API: XorBasis, RollbackXorDsu, solve
src/xor_paths.cpp     implementation (segment tree on time + rollback DSU)
tests/                unit tests, brute-force reference, tiny test framework
```

### Build and test

```bash
make test      # build and run the unit tests
make coverage  # gcov line coverage for src/ and include/
```
