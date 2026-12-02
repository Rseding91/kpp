// cppinput: std::partition, std::stable_partition, std::partition_point, std::is_partitioned, std::partition_copy,
// std::transform_reduce, std::inner_product, std::data and std::empty are the library's (std::partition,
// std::stablePartition, std::partitionPoint, std::isPartitioned, std::partitionCopy, std::transformReduce,
// std::innerProduct, std::data, std::empty): OpenTTD's core/kdtree.hpp `It split = std::partition(begin, end, ...)` and
// gfx_layout.h's hash of a vector, `std::transform_reduce(std::begin(vec), std::end(vec), ...)`. Until 2026-12-02 the
// converter had no name for them and wrote the bare one, which nothing declares ("'partition' is not declared; did you
// mean std::partition?").
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <vector>

struct Grid
{
	std::vector<int> cells;

	bool empty() const { return this->cells.empty(); }
	const int *data() const { return this->cells.data(); }
};

int main()
{
	std::vector<int> values = {5, 2, 8, 1, 9, 4};
	int failures = 0;
	auto split = std::partition(values.begin(), values.end(), [](int v) { return v < 5; });
	if (split - values.begin() != 3 || !std::is_partitioned(values.begin(), values.end(), [](int v) { return v < 5; })) ++failures;
	if (std::partition_point(values.begin(), values.end(), [](int v) { return v < 5; }) != split) ++failures;
	std::vector<int> ordered = {5, 2, 8, 1, 9, 4};
	std::stable_partition(ordered.begin(), ordered.end(), [](int v) { return v % 2 == 0; });
	if (ordered != std::vector<int>{2, 8, 4, 5, 1, 9}) ++failures;
	std::vector<int> small;
	std::vector<int> large;
	std::partition_copy(ordered.begin(), ordered.end(), std::back_inserter(small), std::back_inserter(large), [](int v) { return v < 5; });
	if (small != std::vector<int>{2, 4, 1} || large != std::vector<int>{8, 5, 9}) ++failures;
	size_t hash = std::transform_reduce(std::begin(ordered), std::end(ordered), size_t{0},
		[](size_t a, size_t b) { return a ^ b; },
		[](int x) { return size_t(x) * 3; });
	if (hash != 5) ++failures;
	std::vector<int> weights = {4, 5, 6};
	if (std::inner_product(small.begin(), small.end(), weights.begin(), 0) != 34) ++failures;
	Grid grid{{7, 3}};
	if (std::empty(grid) || std::data(grid)[1] != 3 || !std::empty(Grid{})) ++failures;
	return failures;
}
