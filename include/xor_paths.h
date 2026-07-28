#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace xor_paths {

// Number of bits of an edge weight (weights are < 2^60).
inline constexpr int kBits = 60;

// Linear basis over GF(2) for 60-bit values.
class XorBasis {
 public:
  XorBasis() { cells_.fill(0); }

  // Inserts `value`. Returns the bit position that got occupied, or -1 when the
  // value is already representable (nothing was stored).
  int insert(std::uint64_t value);

  bool representable(std::uint64_t value) const;

  std::uint64_t cell(int bit) const { return cells_[bit]; }
  void set_cell(int bit, std::uint64_t value) { cells_[bit] = value; }

  int size() const;

 private:
  std::array<std::uint64_t, kBits> cells_;
};

// Disjoint set union keeping the XOR distance to the root and, per component,
// the XOR basis of its cycle space. Every mutation can be rolled back, which
// makes it usable inside a DFS over a segment tree on time.
class RollbackXorDsu {
 public:
  explicit RollbackXorDsu(int n);

  // (root, xor distance from `node` to that root).
  std::pair<int, std::uint64_t> find(int node) const;

  // Adds an edge; either merges two components or extends the cycle basis.
  void add_edge(int u, int v, std::uint64_t weight);

  // Opaque marker used to undo every mutation performed after it was taken.
  struct Checkpoint {
    std::size_t unions;
    std::size_t basis_inserts;
  };

  Checkpoint checkpoint() const;
  void rollback(Checkpoint mark);

  bool connected(int u, int v) const { return find(u).first == find(v).first; }

  // True when some walk from u to v has XOR exactly `target`.
  bool walk_exists(int u, int v, std::uint64_t target) const;

 private:
  struct UnionRecord {
    int child_root;
    int parent_root;
  };
  struct BasisRecord {
    int root;
    int bit;
  };

  std::vector<int> parent_;
  std::vector<int> size_;
  std::vector<std::uint64_t> xor_to_parent_;
  std::vector<XorBasis> basis_;
  std::vector<UnionRecord> union_log_;
  std::vector<BasisRecord> basis_log_;

  void insert_into_basis(int root, std::uint64_t value);
};

// Operation encoding: {0, u, v, w} = ADD, {1, u, v} = REMOVE,
// {2, u, v, x} = QUERY.
//
// A QUERY answers how many walks from u to v have XOR equal to x, reported
// modulo 1e9+7. Because walks may repeat vertices, whenever one such walk
// exists there are infinitely many of them, so the answer degenerates to the
// indicator 1 (achievable) / 0 (not achievable), which is what the statement's
// sample output shows.
std::vector<int> solve(int n, std::vector<std::vector<long long>>& operations);

}  // namespace xor_paths
