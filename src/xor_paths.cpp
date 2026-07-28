#include "xor_paths.h"

#include <algorithm>
#include <map>
#include <stdexcept>

namespace xor_paths {
namespace {

constexpr int kAdd = 0;
constexpr int kRemove = 1;
constexpr int kQuery = 2;

std::pair<int, int> edge_key(int u, int v) {
  return u < v ? std::pair<int, int>(u, v) : std::pair<int, int>(v, u);
}

struct TimedEdge {
  int u;
  int v;
  std::uint64_t weight;
};

// Segment tree over the timeline; each node owns the edges alive on its whole
// interval.
class TimeTree {
 public:
  explicit TimeTree(int length) : length_(std::max(length, 1)), nodes_(4 * static_cast<std::size_t>(std::max(length, 1))) {}

  // Edge alive on [from, to).
  void add(int from, int to, const TimedEdge& edge) {
    if (from >= to) return;
    add(1, 0, length_, from, to, edge);
  }

  template <typename Visitor>
  void traverse(RollbackXorDsu& dsu, Visitor&& visit) {
    traverse(1, 0, length_, dsu, visit);
  }

 private:
  void add(std::size_t node, int lo, int hi, int from, int to, const TimedEdge& edge) {
    if (to <= lo || hi <= from) return;
    if (from <= lo && hi <= to) {
      nodes_[node].push_back(edge);
      return;
    }
    const int mid = (lo + hi) / 2;
    add(2 * node, lo, mid, from, to, edge);
    add(2 * node + 1, mid, hi, from, to, edge);
  }

  template <typename Visitor>
  void traverse(std::size_t node, int lo, int hi, RollbackXorDsu& dsu, Visitor& visit) {
    const auto mark = dsu.checkpoint();
    for (const TimedEdge& edge : nodes_[node]) {
      dsu.add_edge(edge.u, edge.v, edge.weight);
    }
    if (hi - lo == 1) {
      visit(lo, dsu);
    } else {
      const int mid = (lo + hi) / 2;
      traverse(2 * node, lo, mid, dsu, visit);
      traverse(2 * node + 1, mid, hi, dsu, visit);
    }
    dsu.rollback(mark);
  }

  int length_;
  std::vector<std::vector<TimedEdge>> nodes_;
};

}  // namespace

int XorBasis::insert(std::uint64_t value) {
  for (int bit = kBits - 1; bit >= 0; --bit) {
    if (((value >> bit) & 1ULL) == 0) continue;
    if (cells_[bit] == 0) {
      cells_[bit] = value;
      return bit;
    }
    value ^= cells_[bit];
  }
  return -1;
}

bool XorBasis::representable(std::uint64_t value) const {
  for (int bit = kBits - 1; bit >= 0 && value != 0; --bit) {
    if (((value >> bit) & 1ULL) == 0) continue;
    if (cells_[bit] == 0) return false;
    value ^= cells_[bit];
  }
  return value == 0;
}

int XorBasis::size() const {
  int count = 0;
  for (std::uint64_t cell : cells_) {
    if (cell != 0) ++count;
  }
  return count;
}

RollbackXorDsu::RollbackXorDsu(int n)
    : parent_(static_cast<std::size_t>(n)),
      size_(static_cast<std::size_t>(n), 1),
      xor_to_parent_(static_cast<std::size_t>(n), 0),
      basis_(static_cast<std::size_t>(n)) {
  for (int i = 0; i < n; ++i) parent_[static_cast<std::size_t>(i)] = i;
}

std::pair<int, std::uint64_t> RollbackXorDsu::find(int node) const {
  std::uint64_t acc = 0;
  while (parent_[static_cast<std::size_t>(node)] != node) {
    acc ^= xor_to_parent_[static_cast<std::size_t>(node)];
    node = parent_[static_cast<std::size_t>(node)];
  }
  return {node, acc};
}

void RollbackXorDsu::insert_into_basis(int root, std::uint64_t value) {
  const int bit = basis_[static_cast<std::size_t>(root)].insert(value);
  if (bit >= 0) basis_log_.push_back({root, bit});
}

void RollbackXorDsu::add_edge(int u, int v, std::uint64_t weight) {
  auto [root_u, xor_u] = find(u);
  auto [root_v, xor_v] = find(v);
  if (root_u == root_v) {
    insert_into_basis(root_u, xor_u ^ xor_v ^ weight);
    return;
  }
  if (size_[static_cast<std::size_t>(root_u)] < size_[static_cast<std::size_t>(root_v)]) {
    std::swap(root_u, root_v);
    std::swap(xor_u, xor_v);
  }
  parent_[static_cast<std::size_t>(root_v)] = root_u;
  xor_to_parent_[static_cast<std::size_t>(root_v)] = xor_u ^ xor_v ^ weight;
  size_[static_cast<std::size_t>(root_u)] += size_[static_cast<std::size_t>(root_v)];
  union_log_.push_back({root_v, root_u});
  for (int bit = 0; bit < kBits; ++bit) {
    const std::uint64_t cell = basis_[static_cast<std::size_t>(root_v)].cell(bit);
    if (cell != 0) insert_into_basis(root_u, cell);
  }
}

RollbackXorDsu::Checkpoint RollbackXorDsu::checkpoint() const {
  return {union_log_.size(), basis_log_.size()};
}

void RollbackXorDsu::rollback(Checkpoint mark) {
  while (basis_log_.size() > mark.basis_inserts) {
    const BasisRecord record = basis_log_.back();
    basis_log_.pop_back();
    basis_[static_cast<std::size_t>(record.root)].set_cell(record.bit, 0);
  }
  while (union_log_.size() > mark.unions) {
    const UnionRecord record = union_log_.back();
    union_log_.pop_back();
    parent_[static_cast<std::size_t>(record.child_root)] = record.child_root;
    xor_to_parent_[static_cast<std::size_t>(record.child_root)] = 0;
    size_[static_cast<std::size_t>(record.parent_root)] -= size_[static_cast<std::size_t>(record.child_root)];
  }
}

bool RollbackXorDsu::walk_exists(int u, int v, std::uint64_t target) const {
  const auto [root_u, xor_u] = find(u);
  const auto [root_v, xor_v] = find(v);
  if (root_u != root_v) return false;
  return basis_[static_cast<std::size_t>(root_u)].representable(xor_u ^ xor_v ^ target);
}

std::vector<int> solve(int n, std::vector<std::vector<long long>>& operations) {
  const int q = static_cast<int>(operations.size());
  TimeTree tree(q);

  struct Alive {
    int since;
    std::uint64_t weight;
  };
  std::map<std::pair<int, int>, Alive> alive;

  struct PendingQuery {
    int index;
    int u;
    int v;
    std::uint64_t target;
  };
  std::vector<PendingQuery> queries;

  auto close = [&](std::map<std::pair<int, int>, Alive>::iterator it, int now) {
    tree.add(it->second.since, now,
             TimedEdge{it->first.first, it->first.second, it->second.weight});
    alive.erase(it);
  };

  for (int time = 0; time < q; ++time) {
    const std::vector<long long>& op = operations[static_cast<std::size_t>(time)];
    if (op.empty()) throw std::invalid_argument("empty operation");
    const long long type = op[0];
    if (type == kAdd || type == kQuery) {
      if (op.size() < 4) throw std::invalid_argument("ADD/QUERY needs 4 fields");
    } else if (type == kRemove) {
      if (op.size() < 3) throw std::invalid_argument("REMOVE needs 3 fields");
    } else {
      throw std::invalid_argument("unknown operation type");
    }

    const int u = static_cast<int>(op[1]);
    const int v = static_cast<int>(op[2]);
    if (u < 0 || v < 0 || u >= n || v >= n) throw std::invalid_argument("node out of range");

    if (type == kAdd) {
      const auto key = edge_key(u, v);
      auto it = alive.find(key);
      if (it != alive.end()) close(it, time);
      alive.emplace(key, Alive{time, static_cast<std::uint64_t>(op[3])});
    } else if (type == kRemove) {
      auto it = alive.find(edge_key(u, v));
      if (it == alive.end()) throw std::invalid_argument("removing a missing edge");
      close(it, time);
    } else {
      queries.push_back({static_cast<int>(queries.size()), u, v,
                         static_cast<std::uint64_t>(op[3])});
      // Query time is recorded through the position in `by_time` below.
    }
  }
  while (!alive.empty()) close(alive.begin(), q);

  // Map each timestamp to the query asked at that moment, if any.
  std::vector<int> query_at(static_cast<std::size_t>(std::max(q, 1)), -1);
  {
    int next = 0;
    for (int time = 0; time < q; ++time) {
      if (operations[static_cast<std::size_t>(time)][0] == kQuery) {
        query_at[static_cast<std::size_t>(time)] = next++;
      }
    }
  }

  std::vector<int> answers(queries.size(), 0);
  RollbackXorDsu dsu(n);
  tree.traverse(dsu, [&](int time, const RollbackXorDsu& state) {
    const int index = query_at[static_cast<std::size_t>(time)];
    if (index < 0) return;
    const PendingQuery& query = queries[static_cast<std::size_t>(index)];
    answers[static_cast<std::size_t>(index)] =
        state.walk_exists(query.u, query.v, query.target) ? 1 : 0;
  });
  return answers;
}

}  // namespace xor_paths
