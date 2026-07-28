#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "brute_force.h"
#include "test_framework.h"
#include "xor_paths.h"

using xor_paths::RollbackXorDsu;
using xor_paths::solve;
using xor_paths::XorBasis;
using Ops = std::vector<std::vector<long long>>;

namespace {

Ops add(int u, int v, unsigned long long w) { return {{0, u, v, static_cast<long long>(w)}}; }

void append(Ops& ops, std::vector<long long> op) { ops.push_back(std::move(op)); }

}  // namespace

TEST(basis_insert_reports_occupied_bit_and_dependency) {
  XorBasis basis;
  CHECK_EQ(basis.insert(0b100), 2);
  CHECK_EQ(basis.insert(0b010), 1);
  CHECK_EQ(basis.insert(0b110), -1);
  CHECK_EQ(basis.insert(0), -1);
  CHECK_EQ(basis.size(), 2);
}

TEST(basis_representable_covers_span_only) {
  XorBasis basis;
  basis.insert(0b1010);
  basis.insert(0b0110);
  CHECK(basis.representable(0));
  CHECK(basis.representable(0b1010));
  CHECK(basis.representable(0b1100));
  CHECK(!basis.representable(0b0001));
  CHECK(!basis.representable(0b1000));
}

TEST(basis_handles_high_bits) {
  XorBasis basis;
  const std::uint64_t high = 1ULL << 59;
  CHECK_EQ(basis.insert(high), 59);
  CHECK(basis.representable(high));
  CHECK(!basis.representable(high >> 1));
}

TEST(dsu_tracks_xor_distance_along_a_path) {
  RollbackXorDsu dsu(4);
  dsu.add_edge(0, 1, 3);
  dsu.add_edge(1, 2, 5);
  CHECK(dsu.connected(0, 2));
  CHECK(dsu.walk_exists(0, 2, 3 ^ 5));
  CHECK(!dsu.walk_exists(0, 2, 1));
  CHECK(dsu.walk_exists(0, 0, 0));
  CHECK(!dsu.walk_exists(0, 3, 0));
}

TEST(dsu_cycle_edge_extends_the_component_basis) {
  RollbackXorDsu dsu(3);
  dsu.add_edge(0, 1, 1);
  dsu.add_edge(1, 2, 2);
  CHECK(!dsu.walk_exists(0, 2, 0));
  dsu.add_edge(0, 2, 4);  // cycle value 1 ^ 2 ^ 4 = 7
  CHECK(dsu.walk_exists(0, 2, 4));
  CHECK(dsu.walk_exists(0, 2, 3));
  CHECK(!dsu.walk_exists(0, 2, 5));
  CHECK(dsu.walk_exists(0, 0, 7));
}

TEST(dsu_rollback_restores_merges_and_basis) {
  RollbackXorDsu dsu(4);
  dsu.add_edge(0, 1, 3);
  const auto mark = dsu.checkpoint();
  dsu.add_edge(1, 2, 5);
  dsu.add_edge(0, 2, 4);  // cycle value 3 ^ 5 ^ 4 = 2
  CHECK(dsu.connected(0, 2));
  CHECK(dsu.walk_exists(0, 0, 2));
  dsu.rollback(mark);
  CHECK(!dsu.connected(0, 2));
  CHECK(dsu.walk_exists(0, 1, 3));
  CHECK(!dsu.walk_exists(0, 0, 2));
  CHECK(dsu.walk_exists(0, 0, 0));
}

TEST(dsu_rollback_is_reentrant_and_idempotent_at_the_same_mark) {
  RollbackXorDsu dsu(3);
  const auto mark = dsu.checkpoint();
  dsu.add_edge(0, 1, 7);
  dsu.rollback(mark);
  dsu.rollback(mark);
  CHECK(!dsu.connected(0, 1));
  dsu.add_edge(0, 1, 9);
  CHECK(dsu.walk_exists(0, 1, 9));
}

TEST(solve_matches_the_statement_example) {
  Ops ops = {{0, 0, 1, 3}, {0, 1, 2, 5}, {2, 0, 2, 6}, {0, 2, 3, 7},
             {2, 0, 3, 1}, {1, 1, 2},    {2, 0, 3, 1}};
  CHECK_EQ(solve(5, ops), (std::vector<int>{1, 1, 0}));
}

TEST(solve_returns_nothing_without_queries) {
  Ops ops = add(0, 1, 4);
  CHECK_EQ(solve(2, ops), std::vector<int>{});
  Ops empty;
  CHECK_EQ(solve(1, empty), std::vector<int>{});
}

TEST(solve_handles_self_queries_and_disconnected_pairs) {
  Ops ops = {{2, 0, 0, 0}, {2, 0, 0, 5}, {2, 0, 1, 0}};
  CHECK_EQ(solve(2, ops), (std::vector<int>{1, 0, 0}));
}

TEST(solve_reweights_an_existing_edge_on_repeated_add) {
  Ops ops = {{0, 0, 1, 3}, {2, 0, 1, 3}, {0, 1, 0, 9}, {2, 0, 1, 3}, {2, 0, 1, 9}};
  CHECK_EQ(solve(2, ops), (std::vector<int>{1, 0, 1}));
}

TEST(solve_treats_edges_as_undirected) {
  Ops ops = {{0, 1, 0, 6}, {2, 0, 1, 6}, {1, 0, 1}, {2, 0, 1, 6}};
  CHECK_EQ(solve(2, ops), (std::vector<int>{1, 0}));
}

TEST(solve_query_sees_edges_added_at_earlier_times_only) {
  Ops ops = {{2, 0, 1, 5}, {0, 0, 1, 5}, {2, 0, 1, 5}};
  CHECK_EQ(solve(2, ops), (std::vector<int>{0, 1}));
}

TEST(solve_uses_the_cycle_space_for_repeated_vertices) {
  // Triangle with XOR 1^2^4 = 7 in its cycle space.
  Ops ops = {{0, 0, 1, 1}, {0, 1, 2, 2}, {0, 0, 2, 4},
             {2, 0, 1, 1}, {2, 0, 1, 1 ^ 7}, {2, 0, 1, 2}};
  CHECK_EQ(solve(3, ops), (std::vector<int>{1, 1, 0}));
}

TEST(solve_supports_sixty_bit_weights) {
  const long long high = 1LL << 59;
  Ops ops = {{0, 0, 1, high}, {0, 1, 2, high}, {2, 0, 2, 0}, {2, 0, 2, high}};
  CHECK_EQ(solve(3, ops), (std::vector<int>{1, 0}));
}

TEST(solve_rejects_malformed_operations) {
  Ops missing_edge = {{1, 0, 1}};
  CHECK_THROWS(solve(2, missing_edge));
  Ops bad_node = {{0, 0, 7, 1}};
  CHECK_THROWS(solve(2, bad_node));
  Ops short_add = {{0, 0, 1}};
  CHECK_THROWS(solve(2, short_add));
  Ops unknown = {{5, 0, 1, 1}};
  CHECK_THROWS(solve(2, unknown));
}

TEST(solve_survives_re_adding_a_removed_edge_many_times) {
  Ops ops;
  std::vector<int> expected;
  for (int round = 0; round < 20; ++round) {
    append(ops, {0, 0, 1, 3});
    append(ops, {2, 0, 1, 3});
    expected.push_back(1);
    append(ops, {1, 0, 1});
    append(ops, {2, 0, 1, 3});
    expected.push_back(0);
  }
  CHECK_EQ(solve(2, ops), expected);
}

TEST(solve_agrees_with_brute_force_on_random_histories) {
  std::mt19937_64 rng(12345);
  for (int iteration = 0; iteration < 200; ++iteration) {
    const int n = 2 + static_cast<int>(rng() % 6);
    const int steps = 1 + static_cast<int>(rng() % 40);
    std::set<std::pair<int, int>> live;
    Ops ops;
    for (int step = 0; step < steps; ++step) {
      const int roll = static_cast<int>(rng() % 10);
      if (roll < 4 || (roll < 7 && live.empty())) {
        int u = static_cast<int>(rng() % static_cast<unsigned>(n));
        int v = static_cast<int>(rng() % static_cast<unsigned>(n));
        if (u == v) continue;
        if (u > v) std::swap(u, v);
        live.insert({u, v});
        append(ops, {0, u, v, static_cast<long long>(rng() % 16)});
      } else if (roll < 7) {
        auto it = live.begin();
        std::advance(it, static_cast<long>(rng() % live.size()));
        append(ops, {1, it->first, it->second});
        live.erase(it);
      } else {
        append(ops, {2, static_cast<int>(rng() % static_cast<unsigned>(n)),
                     static_cast<int>(rng() % static_cast<unsigned>(n)),
                     static_cast<long long>(rng() % 16)});
      }
    }
    CHECK_EQ(solve(n, ops), brute::solve(n, ops));
  }
}

TEST(solve_agrees_with_brute_force_on_wide_weight_histories) {
  std::mt19937_64 rng(98765);
  for (int iteration = 0; iteration < 50; ++iteration) {
    const int n = 3 + static_cast<int>(rng() % 4);
    Ops ops;
    std::set<std::pair<int, int>> live;
    for (int step = 0; step < 30; ++step) {
      int u = static_cast<int>(rng() % static_cast<unsigned>(n));
      int v = static_cast<int>(rng() % static_cast<unsigned>(n));
      if (u == v) v = (v + 1) % n;
      if (u > v) std::swap(u, v);
      if (!live.empty() && rng() % 4 == 0) {
        auto it = live.begin();
        std::advance(it, static_cast<long>(rng() % live.size()));
        append(ops, {1, it->first, it->second});
        live.erase(it);
      } else {
        live.insert({u, v});
        append(ops, {0, u, v, static_cast<long long>(rng() % (1ULL << 60))});
      }
      append(ops, {2, static_cast<int>(rng() % static_cast<unsigned>(n)),
                   static_cast<int>(rng() % static_cast<unsigned>(n)),
                   static_cast<long long>(rng() % (1ULL << 60))});
    }
    CHECK_EQ(solve(n, ops), brute::solve(n, ops));
  }
}

TEST(solve_scales_to_a_large_history) {
  const int n = 50000;
  Ops ops;
  for (int i = 0; i + 1 < n; ++i) append(ops, {0, i, i + 1, i % 1024});
  for (int i = 0; i < 20000; ++i) {
    append(ops, {2, i, i + 1, static_cast<long long>(i % 1024)});
  }
  const std::vector<int> answers = solve(n, ops);
  CHECK_EQ(answers.size(), static_cast<std::size_t>(20000));
  bool all_one = true;
  for (int answer : answers) all_one = all_one && answer == 1;
  CHECK(all_one);
}

int main() { return ::testing::run_all(); }
