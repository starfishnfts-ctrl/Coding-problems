#include <cstdint>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "brute_walks.h"
#include "test_framework.h"
#include "xor_walks.h"

using xor_walks::count_walks;
using xor_walks::CoordinateBasis;
using xor_walks::Edge;
using xor_walks::kMod;
using xor_walks::Matrix;
using xor_walks::solve_with_length;
using Ops = std::vector<std::vector<long long>>;

TEST(matrix_identity_is_neutral_and_pow_zero_is_identity) {
  Matrix m(2);
  m.at(0, 0) = 1;
  m.at(0, 1) = 2;
  m.at(1, 0) = 3;
  m.at(1, 1) = 4;
  const Matrix product = m * Matrix::identity(2);
  CHECK_EQ(product.at(0, 1), 2ULL);
  CHECK_EQ(product.at(1, 0), 3ULL);
  const Matrix zero_power = m.pow(0);
  CHECK_EQ(zero_power.at(0, 0), 1ULL);
  CHECK_EQ(zero_power.at(0, 1), 0ULL);
  CHECK_EQ(m.size(), 2);
}

TEST(matrix_pow_counts_walks_and_wraps_modulo) {
  Matrix m(2);
  m.at(0, 1) = 1;
  m.at(1, 0) = 1;
  const Matrix squared = m.pow(2);
  const Matrix cubed = m.pow(3);
  CHECK_EQ(squared.at(0, 0), 1ULL);
  CHECK_EQ(cubed.at(0, 0), 0ULL);
  CHECK_EQ(cubed.at(0, 1), 1ULL);

  Matrix big(1);
  big.at(0, 0) = kMod - 1;
  const Matrix big_squared = big.pow(2);
  CHECK_EQ(big_squared.at(0, 0), 1ULL);
}

TEST(matrix_multiplication_rejects_size_mismatch) {
  Matrix a(2);
  Matrix b(3);
  CHECK_THROWS(a * b);
}

TEST(coordinate_basis_expresses_span_members) {
  CoordinateBasis basis;
  basis.insert(0b001);
  basis.insert(0b010);
  basis.insert(0b011);  // dependent
  CHECK_EQ(basis.dimension(), 2);
  CHECK_EQ(basis.coordinates(0), 0LL);
  CHECK(basis.coordinates(0b011) >= 0);
  CHECK_EQ(basis.coordinates(0b100), -1LL);
}

TEST(coordinate_basis_coordinates_are_linear) {
  CoordinateBasis basis;
  basis.insert(0b1011);
  basis.insert(0b0110);
  const long long a = basis.coordinates(0b1011);
  const long long b = basis.coordinates(0b0110);
  CHECK_EQ(basis.coordinates(0b1011 ^ 0b0110), a ^ b);
}

TEST(count_walks_handles_length_zero) {
  const std::vector<Edge> edges = {{0, 1, 5}};
  CHECK_EQ(count_walks(2, edges, 0, 0, 0, 0), 1ULL);
  CHECK_EQ(count_walks(2, edges, 0, 0, 5, 0), 0ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 0, 0), 0ULL);
}

TEST(count_walks_on_a_single_edge_alternates_with_parity) {
  const std::vector<Edge> edges = {{0, 1, 5}};
  CHECK_EQ(count_walks(2, edges, 0, 1, 5, 1), 1ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 5, 2), 0ULL);
  CHECK_EQ(count_walks(2, edges, 0, 0, 0, 2), 1ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 5, 3), 1ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 0, 3), 0ULL);
}

TEST(count_walks_returns_zero_across_components) {
  const std::vector<Edge> edges = {{0, 1, 1}};
  CHECK_EQ(count_walks(3, edges, 0, 2, 0, 4), 0ULL);
  CHECK_EQ(count_walks(3, edges, 0, 2, 0, 0), 0ULL);
}

TEST(count_walks_returns_zero_outside_the_weight_span) {
  const std::vector<Edge> edges = {{0, 1, 1}, {1, 2, 2}};
  CHECK_EQ(count_walks(3, edges, 0, 2, 4, 2), 0ULL);
  CHECK_EQ(count_walks(3, edges, 0, 2, 3, 2), 1ULL);
}

TEST(count_walks_counts_parallel_routes_on_a_square) {
  // Square 0-1-2-3-0, all weights zero: walks of length 2 from 0 to 2 go via 1
  // or via 3.
  const std::vector<Edge> edges = {{0, 1, 0}, {1, 2, 0}, {2, 3, 0}, {3, 0, 0}};
  CHECK_EQ(count_walks(4, edges, 0, 2, 0, 2), 2ULL);
  CHECK_EQ(count_walks(4, edges, 0, 2, 0, 3), 0ULL);
  CHECK_EQ(count_walks(4, edges, 0, 0, 0, 2), 2ULL);
}

TEST(count_walks_splits_a_triangle_by_xor_value) {
  const std::vector<Edge> edges = {{0, 1, 1}, {1, 2, 2}, {0, 2, 4}};
  // Length 2 from 0 to 2: 0-1-2 (xor 3) and 0-2-2? no; also 0-2 then 2-... the
  // only length-2 walks reaching 2 are 0-1-2 and 0-2-...-2 does not exist.
  CHECK_EQ(count_walks(3, edges, 0, 2, 3, 2), 1ULL);
  CHECK_EQ(count_walks(3, edges, 0, 2, 4, 2), 0ULL);
  // Length 3 closed walks at 0: around the triangle both ways (xor 7).
  CHECK_EQ(count_walks(3, edges, 0, 0, 7, 3), 2ULL);
}

TEST(count_walks_handles_huge_lengths) {
  const std::vector<Edge> edges = {{0, 1, 0}};
  // Walks of even length from 0 back to 0 on one edge: exactly one.
  CHECK_EQ(count_walks(2, edges, 0, 0, 0, 1000000000000000000ULL), 1ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 0, 1000000000000000000ULL), 0ULL);
  CHECK_EQ(count_walks(2, edges, 0, 1, 0, 999999999999999999ULL), 1ULL);
}

TEST(count_walks_reduces_modulo_for_dense_graphs) {
  // Complete graph on 4 zero-weight nodes: walks of length k are 3^k / ... but
  // any large power must stay inside the modulus.
  std::vector<Edge> edges;
  for (int u = 0; u < 4; ++u) {
    for (int v = u + 1; v < 4; ++v) edges.push_back({u, v, 0});
  }
  const std::uint64_t answer = count_walks(4, edges, 0, 1, 0, 1000000007ULL);
  CHECK(answer < kMod);
  // Closed and open walk counts must sum to the total 3^k walks of that length.
  const std::uint64_t closed = count_walks(4, edges, 0, 0, 0, 5);
  const std::uint64_t open = count_walks(4, edges, 0, 1, 0, 5);
  CHECK_EQ((closed + 3 * open) % kMod, 243ULL);
}

TEST(count_walks_rejects_out_of_range_nodes_and_oversized_work) {
  const std::vector<Edge> edges = {{0, 1, 1}};
  CHECK_THROWS(count_walks(2, edges, 0, 5, 0, 2));
  CHECK_THROWS(count_walks(2, edges, -1, 1, 0, 2));
  CHECK_THROWS(count_walks(2, edges, 0, 1, 1, 1, /*max_work=*/1));

  // Budget exceeded by the component size rather than the basis dimension.
  const std::vector<Edge> path = {{0, 1, 0}, {1, 2, 0}, {2, 3, 0}, {3, 4, 0}};
  CHECK_THROWS(count_walks(5, path, 0, 4, 0, 3, /*max_work=*/4));
  CHECK_EQ(count_walks(5, path, 0, 4, 0, 4, /*max_work=*/125), 1ULL);
}

TEST(count_walks_supports_sixty_bit_weights) {
  const std::uint64_t high = 1ULL << 59;
  const std::vector<Edge> edges = {{0, 1, high}, {1, 2, high}};
  CHECK_EQ(count_walks(3, edges, 0, 2, 0, 2), 1ULL);
  CHECK_EQ(count_walks(3, edges, 0, 2, high, 2), 0ULL);
}

TEST(solve_with_length_answers_both_query_kinds_over_time) {
  Ops ops = {{0, 0, 1, 3},    {0, 1, 2, 5}, {2, 0, 2, 6},
             {3, 0, 2, 6, 2}, {3, 0, 2, 6, 4}, {1, 1, 2}, {2, 0, 2, 6},
             {3, 0, 2, 6, 2}};
  // Length 4 from 0 to 2 with xor 6: 0-1-0-1-2 and 0-1-2-1-2.
  CHECK_EQ(solve_with_length(3, ops), (std::vector<long long>{1, 1, 2, 0, 0}));
}

TEST(solve_with_length_replaces_weights_and_rejects_bad_input) {
  Ops reweight = {{0, 0, 1, 3}, {3, 0, 1, 3, 1}, {0, 1, 0, 9}, {3, 0, 1, 3, 1}, {3, 0, 1, 9, 1}};
  CHECK_EQ(solve_with_length(2, reweight), (std::vector<long long>{1, 0, 1}));

  Ops missing_edge = {{1, 0, 1}};
  CHECK_THROWS(solve_with_length(2, missing_edge));
  Ops short_query = {{3, 0, 1, 1}};
  CHECK_THROWS(solve_with_length(2, short_query));
  Ops unknown = {{7, 0, 1, 1}};
  CHECK_THROWS(solve_with_length(2, unknown));
  Ops empty_op = {{}};
  CHECK_THROWS(solve_with_length(2, empty_op));
  Ops bad_node = {{0, 0, 4, 1}};
  CHECK_THROWS(solve_with_length(2, bad_node));
}

TEST(count_walks_agrees_with_brute_force_dp) {
  std::mt19937_64 rng(2024);
  constexpr int kBits = 3;
  for (int iteration = 0; iteration < 120; ++iteration) {
    const int n = 2 + static_cast<int>(rng() % 4);
    std::set<std::pair<int, int>> seen;
    std::vector<Edge> edges;
    const int edge_count = 1 + static_cast<int>(rng() % 5);
    for (int i = 0; i < edge_count; ++i) {
      int u = static_cast<int>(rng() % static_cast<unsigned>(n));
      int v = static_cast<int>(rng() % static_cast<unsigned>(n));
      if (u == v) continue;
      if (u > v) std::swap(u, v);
      if (!seen.insert({u, v}).second) continue;
      edges.push_back({u, v, rng() % (1ULL << kBits)});
    }
    const int u = static_cast<int>(rng() % static_cast<unsigned>(n));
    const int v = static_cast<int>(rng() % static_cast<unsigned>(n));
    const std::uint64_t target = rng() % (1ULL << kBits);
    const int length = static_cast<int>(rng() % 7);
    CHECK_EQ(count_walks(n, edges, u, v, target, static_cast<std::uint64_t>(length)),
             brute::count_walks(n, edges, u, v, target, length, kBits));
  }
}

int main() { return ::testing::run_all(); }
