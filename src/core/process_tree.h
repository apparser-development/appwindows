#pragma once

#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace appwindows::core {

inline std::unordered_set<int> process_descendants(
    int root, const std::unordered_map<int, int>& parents) {
  std::unordered_set<int> result{root};
  std::vector<int> pending{root};
  std::unordered_multimap<int, int> children;
  children.reserve(parents.size());
  for (const auto& [pid, parent] : parents) children.emplace(parent, pid);
  while (!pending.empty()) {
    const int parent = pending.back();
    pending.pop_back();
    const auto [first, last] = children.equal_range(parent);
    for (auto it = first; it != last; ++it) {
      if (result.insert(it->second).second) pending.push_back(it->second);
    }
  }
  return result;
}

}  // namespace appwindows::core
