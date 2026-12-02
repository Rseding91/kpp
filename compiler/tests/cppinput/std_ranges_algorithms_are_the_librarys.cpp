// cppinput: std::ranges' algorithms over a whole range are the library's std::ranges in its names
// (std::ranges::count_if is std::ranges::countIf, lower_bound lowerBound, ...), std::views::take and filter its takeView
// and filterView, and std::ranges::next and distance its ranges::next(it, n, bound) and ranges::distance(range). As
// OpenTTD calls them: a member function as count_if's predicate (graph_gui.cpp), copy's result's `out`
// (industry_gui.cpp), minmax of a view by a structured binding (economy.cpp), next with a bound over a filtered span
// and its iterator's base() (script_order.cpp).
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <span>
#include <vector>

struct Goods {
	int32_t amount;

	bool HasHistory() const { return this->amount > 0; }
};

struct Order {
	int32_t id;
	bool implicit;
};

static std::span<const Order> Orders(const std::vector<Order> &orders)
{
	return std::span<const Order>(orders.data(), orders.size());
}

int main()
{
	std::vector<Goods> goods = {{0}, {3}, {5}};
	if (std::ranges::count_if(goods, &Goods::HasHistory) != 2) return 1;
	if (!std::ranges::any_of(goods, [](const Goods &g) { return g.amount == 5; })) return 2;

	std::vector<int32_t> values = {7, 1, 5, 3};
	std::ranges::sort(values);
	if (*std::ranges::lower_bound(values, 4) != 5 || !std::ranges::binary_search(values, 7)) return 3;

	int32_t copied[6];
	auto r = std::ranges::copy(values, std::begin(copied));
	std::fill(r.out, std::end(copied), -1);
	if (copied[3] != 7 || copied[4] != -1) return 4;

	auto [least, greatest] = std::ranges::minmax(values | std::views::take(3) | std::views::transform([](int32_t v) { return v * 2; }));
	if (least != 2 || greatest != 10) return 5;

	std::vector<Order> orders = {{1, false}, {2, true}, {3, false}, {4, false}};
	auto all_orders = Orders(orders);
	auto real_orders = all_orders | std::views::filter([](const Order &order) { return !order.implicit; });
	if (std::ranges::distance(real_orders) != 3) return 6;
	auto it = std::ranges::next(std::begin(real_orders), 1, std::end(real_orders));
	if (it == std::end(real_orders) || it->id != 3) return 7;
	if (std::distance(std::begin(all_orders), it.base()) != 2) return 8;
	return 0;
}
