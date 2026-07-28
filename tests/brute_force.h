#pragma once

// Straightforward reference implementation used to cross-check `solve`: it
// rebuilds the graph from scratch for every query and answers with a BFS plus
// Gaussian elimination.

#include <cstdint>
#include <map>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace brute {

inline std::vector<int> solve(int n, const std::vector<std::vector<long long>>& operations) {
  std::map<std::pair<int, int>, std::uint64_t> edges;
  std::vector<int> answers;

  for (const std::vector<long long>& op : operations) {
    const int u = static_cast<int>(op[1]);
    const int v = static_cast<int>(op[2]);
    const std::pair<int, int> key = u < v ? std::make_pair(u, v) : std::make_pair(v, u);
    if (op[0] == 0) {
      edges[key] = static_cast<std::uint64_t>(op[3]);
      continue;
    }
    if (op[0] == 1) {
      if (edges.erase(key) == 0) throw std::invalid_argument("removing a missing edge");
      continue;
    }

    std::vector<std::vector<std::pair<int, std::uint64_t>>> adjacency(static_cast<std::size_t>(n));
    for (const auto& [ends, weight] : edges) {
      adjacency[static_cast<std::size_t>(ends.first)].push_back({ends.second, weight});
      adjacency[static_cast<std::size_t>(ends.second)].push_back({ends.first, weight});
    }

    std::vector<char> seen(static_cast<std::size_t>(n), 0);
    std::vector<std::uint64_t> distance(static_cast<std::size_t>(n), 0);
    std::vector<std::uint64_t> basis;
    std::queue<int> frontier;
    frontier.push(u);
    seen[static_cast<std::size_t>(u)] = 1;
    while (!frontier.empty()) {
      const int node = frontier.front();
      frontier.pop();
      for (const auto& [next, weight] : adjacency[static_cast<std::size_t>(node)]) {
        if (!seen[static_cast<std::size_t>(next)]) {
          seen[static_cast<std::size_t>(next)] = 1;
          distance[static_cast<std::size_t>(next)] =
              distance[static_cast<std::size_t>(node)] ^ weight;
          frontier.push(next);
        } else {
          std::uint64_t cycle = distance[static_cast<std::size_t>(node)] ^
                                distance[static_cast<std::size_t>(next)] ^ weight;
          for (std::uint64_t element : basis) cycle = std::min(cycle, cycle ^ element);
          if (cycle != 0) basis.push_back(cycle);
        }
      }
    }

    if (!seen[static_cast<std::size_t>(v)]) {
      answers.push_back(0);
      continue;
    }
    std::uint64_t target = distance[static_cast<std::size_t>(u)] ^
                           distance[static_cast<std::size_t>(v)] ^
                           static_cast<std::uint64_t>(op[3]);
    for (std::uint64_t element : basis) target = std::min(target, target ^ element);
    answers.push_back(target == 0 ? 1 : 0);
  }
  return answers;
}

}  // namespace brute
