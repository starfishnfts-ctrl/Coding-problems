#pragma once

// Reference implementation for fixed-length XOR walk counting: plain dynamic
// programming over (step, node, xor value). Only usable when the weights are
// small, since the state space is 2^bits.

#include <cstdint>
#include <vector>

#include "xor_walks.h"

namespace brute {

inline std::uint64_t count_walks(int n, const std::vector<xor_walks::Edge>& edges, int u, int v,
                                 std::uint64_t target, int length, int bits) {
  const std::size_t values = static_cast<std::size_t>(1) << bits;
  std::vector<std::vector<std::uint64_t>> current(
      static_cast<std::size_t>(n), std::vector<std::uint64_t>(values, 0));
  current[static_cast<std::size_t>(u)][0] = 1;

  for (int step = 0; step < length; ++step) {
    std::vector<std::vector<std::uint64_t>> next(
        static_cast<std::size_t>(n), std::vector<std::uint64_t>(values, 0));
    for (const xor_walks::Edge& edge : edges) {
      for (std::size_t value = 0; value < values; ++value) {
        const std::size_t moved = value ^ static_cast<std::size_t>(edge.weight);
        const std::uint64_t from_u = current[static_cast<std::size_t>(edge.u)][value];
        const std::uint64_t from_v = current[static_cast<std::size_t>(edge.v)][value];
        if (from_u != 0) {
          auto& cell = next[static_cast<std::size_t>(edge.v)][moved];
          cell = (cell + from_u) % xor_walks::kMod;
        }
        if (from_v != 0) {
          auto& cell = next[static_cast<std::size_t>(edge.u)][moved];
          cell = (cell + from_v) % xor_walks::kMod;
        }
      }
    }
    current = std::move(next);
  }
  return current[static_cast<std::size_t>(v)][static_cast<std::size_t>(target)];
}

}  // namespace brute
