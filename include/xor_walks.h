#pragma once

// Follow-up variant of the dynamic XOR path problem: count the walks of an
// exact length whose edge weights XOR to a given value.

#include <cstdint>
#include <vector>

namespace xor_walks {

inline constexpr std::uint64_t kMod = 1000000007ULL;

// Square matrix over Z/kMod.
class Matrix {
 public:
  Matrix() = default;
  explicit Matrix(int size) : size_(size), cells_(static_cast<std::size_t>(size) * static_cast<std::size_t>(size), 0) {}

  static Matrix identity(int size);

  int size() const { return size_; }
  std::uint64_t& at(int row, int col) { return cells_[index(row, col)]; }
  std::uint64_t at(int row, int col) const { return cells_[index(row, col)]; }

  Matrix operator*(const Matrix& other) const;

  // Repeated squaring; `power == 0` yields the identity.
  Matrix pow(std::uint64_t power) const;

 private:
  std::size_t index(int row, int col) const {
    return static_cast<std::size_t>(row) * static_cast<std::size_t>(size_) + static_cast<std::size_t>(col);
  }

  int size_ = 0;
  std::vector<std::uint64_t> cells_;
};

// Basis of the GF(2) span of a set of 60-bit weights, able to express any
// member of the span in basis coordinates.
class CoordinateBasis {
 public:
  void insert(std::uint64_t value);

  int dimension() const { return dimension_; }

  // Coordinates of `value` in the basis, or -1 when it is outside the span.
  long long coordinates(std::uint64_t value) const;

 private:
  std::uint64_t pivot_value_[60] = {};
  int pivot_index_[60] = {};
  int dimension_ = 0;
};

struct Edge {
  int u;
  int v;
  std::uint64_t weight;
};

// Number of walks with exactly `length` edges from `u` to `v` whose weights
// XOR to `target`, modulo kMod. Cost is O(2^d * c^3 * log length) where c is
// the size of the component holding `u` and d the dimension of the span of its
// edge weights; `max_work` bounds 2^d * c^3 and throws when exceeded.
std::uint64_t count_walks(int n, const std::vector<Edge>& edges, int u, int v,
                          std::uint64_t target, std::uint64_t length,
                          std::uint64_t max_work = 100000000ULL);

// Operation encoding, extending the one from xor_paths:
//   {0, u, v, w}    ADD (replaces the weight when the edge exists)
//   {1, u, v}       REMOVE
//   {2, u, v, x}    QUERY: does any walk u -> v have XOR x? (1 / 0)
//   {3, u, v, x, k} QUERY: how many walks u -> v of exactly k edges have XOR x?
std::vector<long long> solve_with_length(int n, std::vector<std::vector<long long>>& operations,
                                         std::uint64_t max_work = 100000000ULL);

}  // namespace xor_walks
