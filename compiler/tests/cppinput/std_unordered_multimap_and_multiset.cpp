// cppinput: std::unordered_multimap and std::unordered_multiset convert to the library's hashed multi containers (OpenTTD's
// content client keeps its reverse dependencies in one); until 2026-12-02 they were left as they were, undeclared
#include <unordered_map>
#include <unordered_set>

struct Dependencies
{
  std::unordered_multimap<int, int> reverse;
};

int main()
{
  Dependencies dependencies;
  dependencies.reverse.emplace(1, 10);
  dependencies.reverse.emplace(2, 20);
  dependencies.reverse.emplace(1, 11);
  int sum = 0;
  auto range = dependencies.reverse.equal_range(1);
  for (auto it = range.first; it != range.second; ++it)
    sum += it->second;
  std::unordered_multiset<int> seen = {3, 3, 4};
  dependencies.reverse.clear();
  return sum == 21 && seen.count(3) == 2 && dependencies.reverse.empty() ? 0 : 1;
}
