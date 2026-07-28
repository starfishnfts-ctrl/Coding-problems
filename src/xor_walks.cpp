#include "xor_walks.h"

#include <algorithm>
#include <bitset>
#include <map>
#include <queue>
#include <stdexcept>
#include <utility>

#include "xor_paths.h"

namespace xor_walks {
namespace {

constexpr int kAdd = 0;
constexpr int kRemove = 1;
constexpr int kQueryReachable = 2;
constexpr int kQueryLength = 3;

std::uint64_t power_mod(std::uint64_t base, std::uint64_t exponent) {
  std::uint64_t result = 1;
  base %= kMod;
  while (exponent > 0) {
    if ((exponent & 1ULL) != 0) result = result * base % kMod;
    base = base * base % kMod;
    exponent >>= 1;
  }
  return result;
}

std::pair<int, int> edge_key(int u, int v) {
  return u < v ? std::pair<int, int>(u, v) : std::pair<int, int>(v, u);
}

bool parity(long long mask) {
  return (std::bitset<64>(static_cast<unsigned long long>(mask)).count() & 1U) != 0;
}

// Multiplies while staying below `cap`; throws as soon as the product would
// exceed it, so oversized instances fail fast instead of running forever.
void accumulate_work(std::uint64_t& work, std::uint64_t factor, std::uint64_t cap) {
  if (factor != 0 && work > cap / factor) {
    throw std::runtime_error("instance too large for exact walk counting");
  }
  work *= factor;
}

// Component of `source` plus the edges inside it, renumbered from 0.
struct Component {
  std::vector<int> local;  // global node -> local index, -1 when outside
  int size = 0;
  std::vector<Edge> edges;
};

Component explore(int n, const std::vector<Edge>& edges, int source) {
  std::vector<std::vector<std::pair<int, std::uint64_t>>> adjacency(static_cast<std::size_t>(n));
  for (const Edge& edge : edges) {
    adjacency[static_cast<std::size_t>(edge.u)].push_back({edge.v, edge.weight});
    adjacency[static_cast<std::size_t>(edge.v)].push_back({edge.u, edge.weight});
  }

  Component component;
  component.local.assign(static_cast<std::size_t>(n), -1);
  std::queue<int> frontier;
  frontier.push(source);
  component.local[static_cast<std::size_t>(source)] = component.size++;
  while (!frontier.empty()) {
    const int node = frontier.front();
    frontier.pop();
    for (const auto& [next, weight] : adjacency[static_cast<std::size_t>(node)]) {
      if (component.local[static_cast<std::size_t>(next)] < 0) {
        component.local[static_cast<std::size_t>(next)] = component.size++;
        frontier.push(next);
      }
    }
  }
  for (const Edge& edge : edges) {
    const int u = component.local[static_cast<std::size_t>(edge.u)];
    if (u < 0) continue;
    component.edges.push_back({u, component.local[static_cast<std::size_t>(edge.v)], edge.weight});
  }
  return component;
}

}  // namespace

Matrix Matrix::identity(int size) {
  Matrix result(size);
  for (int i = 0; i < size; ++i) result.at(i, i) = 1;
  return result;
}

Matrix Matrix::operator*(const Matrix& other) const {
  if (size_ != other.size_) throw std::invalid_argument("matrix size mismatch");
  Matrix result(size_);
  for (int i = 0; i < size_; ++i) {
    for (int k = 0; k < size_; ++k) {
      const std::uint64_t left = at(i, k);
      if (left == 0) continue;
      for (int j = 0; j < size_; ++j) {
        result.at(i, j) = (result.at(i, j) + left * other.at(k, j)) % kMod;
      }
    }
  }
  return result;
}

Matrix Matrix::pow(std::uint64_t power) const {
  Matrix result = identity(size_);
  Matrix base = *this;
  while (power > 0) {
    if ((power & 1ULL) != 0) result = result * base;
    base = base * base;
    power >>= 1;
  }
  return result;
}

void CoordinateBasis::insert(std::uint64_t value) {
  for (int bit = 59; bit >= 0; --bit) {
    if (((value >> bit) & 1ULL) == 0) continue;
    if (pivot_value_[bit] == 0) {
      pivot_value_[bit] = value;
      pivot_index_[bit] = dimension_++;
      return;
    }
    value ^= pivot_value_[bit];
  }
}

long long CoordinateBasis::coordinates(std::uint64_t value) const {
  long long mask = 0;
  for (int bit = 59; bit >= 0 && value != 0; --bit) {
    if (((value >> bit) & 1ULL) == 0) continue;
    if (pivot_value_[bit] == 0) return -1;
    value ^= pivot_value_[bit];
    mask ^= 1LL << pivot_index_[bit];
  }
  return value == 0 ? mask : -1;
}

std::uint64_t count_walks(int n, const std::vector<Edge>& edges, int u, int v,
                          std::uint64_t target, std::uint64_t length,
                          std::uint64_t max_work) {
  if (u < 0 || v < 0 || u >= n || v >= n) throw std::invalid_argument("node out of range");
  if (length == 0) return (u == v && target == 0) ? 1 : 0;

  const Component component = explore(n, edges, u);
  const int local_v = component.local[static_cast<std::size_t>(v)];
  if (local_v < 0) return 0;
  const int local_u = component.local[static_cast<std::size_t>(u)];

  CoordinateBasis basis;
  for (const Edge& edge : component.edges) basis.insert(edge.weight);
  const int dimension = basis.dimension();
  const long long target_coordinates = basis.coordinates(target);
  if (target_coordinates < 0) return 0;

  const auto size = static_cast<std::uint64_t>(component.size);
  std::uint64_t work = 1ULL << dimension;
  if (work > max_work) throw std::runtime_error("instance too large for exact walk counting");
  accumulate_work(work, size, max_work);
  accumulate_work(work, size, max_work);
  accumulate_work(work, size, max_work);

  std::vector<long long> edge_coordinates;
  edge_coordinates.reserve(component.edges.size());
  for (const Edge& edge : component.edges) {
    edge_coordinates.push_back(basis.coordinates(edge.weight));
  }

  std::uint64_t total = 0;
  const long long characters = 1LL << dimension;
  for (long long character = 0; character < characters; ++character) {
    Matrix adjacency(component.size);
    for (std::size_t i = 0; i < component.edges.size(); ++i) {
      const Edge& edge = component.edges[i];
      const std::uint64_t sign = parity(character & edge_coordinates[i]) ? kMod - 1 : 1;
      adjacency.at(edge.u, edge.v) = (adjacency.at(edge.u, edge.v) + sign) % kMod;
      adjacency.at(edge.v, edge.u) = (adjacency.at(edge.v, edge.u) + sign) % kMod;
    }
    const Matrix powered = adjacency.pow(length);
    const std::uint64_t walks = powered.at(local_u, local_v);
    if (parity(character & target_coordinates)) {
      total = (total + kMod - walks) % kMod;
    } else {
      total = (total + walks) % kMod;
    }
  }
  return total * power_mod(power_mod(2, static_cast<std::uint64_t>(dimension)), kMod - 2) % kMod;
}

std::vector<long long> solve_with_length(int n, std::vector<std::vector<long long>>& operations,
                                         std::uint64_t max_work) {
  std::map<std::pair<int, int>, std::uint64_t> live;
  std::vector<long long> answers;

  for (const std::vector<long long>& op : operations) {
    if (op.empty()) throw std::invalid_argument("empty operation");
    const long long type = op[0];
    const std::size_t expected = type == kRemove ? 3 : (type == kQueryLength ? 5 : 4);
    if (type != kAdd && type != kRemove && type != kQueryReachable && type != kQueryLength) {
      throw std::invalid_argument("unknown operation type");
    }
    if (op.size() < expected) throw std::invalid_argument("operation is missing fields");

    const int u = static_cast<int>(op[1]);
    const int v = static_cast<int>(op[2]);
    if (u < 0 || v < 0 || u >= n || v >= n) throw std::invalid_argument("node out of range");

    if (type == kAdd) {
      live[edge_key(u, v)] = static_cast<std::uint64_t>(op[3]);
      continue;
    }
    if (type == kRemove) {
      if (live.erase(edge_key(u, v)) == 0) throw std::invalid_argument("removing a missing edge");
      continue;
    }

    std::vector<Edge> edges;
    edges.reserve(live.size());
    for (const auto& [ends, weight] : live) edges.push_back({ends.first, ends.second, weight});

    if (type == kQueryLength) {
      const std::uint64_t count =
          count_walks(n, edges, u, v, static_cast<std::uint64_t>(op[3]),
                      static_cast<std::uint64_t>(op[4]), max_work);
      answers.push_back(static_cast<long long>(count));
      continue;
    }

    xor_paths::RollbackXorDsu dsu(n);
    for (const Edge& edge : edges) dsu.add_edge(edge.u, edge.v, edge.weight);
    answers.push_back(dsu.walk_exists(u, v, static_cast<std::uint64_t>(op[3])) ? 1 : 0);
  }
  return answers;
}

}  // namespace xor_walks
