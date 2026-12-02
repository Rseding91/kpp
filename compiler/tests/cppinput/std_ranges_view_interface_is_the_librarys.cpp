// cppinput: std::ranges::view_interface is the library's std::ViewInterface and std::ranges::viewable_range its
// std::ViewableRange. As OpenTTD writes them (misc/alternating_iterator.hpp): a view that names its iterator as
// view_interface's argument and calls none of the members it gives, built from a viewable_range parameter while its
// class's template argument is deduced from the other one (textfile_gui.cpp's `AlternatingView{this->lines, it}`), and
// a view that names itself and takes empty(), size(), front() and back() from view_interface.
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <vector>

template <typename Titer>
class BackwardsIterator {
public:
	using value_type = typename std::iterator_traits<Titer>::value_type;
	using difference_type = std::ptrdiff_t;
	using iterator_category = std::forward_iterator_tag;
	using pointer = typename std::iterator_traits<Titer>::pointer;
	using reference = typename std::iterator_traits<Titer>::reference;

	BackwardsIterator() = default;
	BackwardsIterator(Titer position) : position(position) {}

	bool operator==(const BackwardsIterator &rhs) const { return this->position == rhs.position; }
	reference operator*() const { return *std::prev(this->position); }

	BackwardsIterator &operator++()
	{
		--this->position;
		return *this;
	}

	BackwardsIterator operator++(int)
	{
		BackwardsIterator result = *this;
		++*this;
		return result;
	}

private:
	Titer position;
};

template <typename Titer>
class BackwardsView : public std::ranges::view_interface<BackwardsIterator<Titer>> {
public:
	BackwardsView(std::ranges::viewable_range auto &&range, Titer middle) : first(std::ranges::begin(range)), middle(middle) {}

	auto begin() const { return BackwardsIterator<Titer>{this->middle}; }
	auto end() const { return BackwardsIterator<Titer>{this->first}; }

private:
	Titer first;
	Titer middle;
};

class Window : public std::ranges::view_interface<Window> {
public:
	Window(const std::vector<int32_t> &values, size_t from, size_t to) : values(&values), from(from), to(to) {}

	auto begin() const { return this->values->begin() + this->from; }
	auto end() const { return this->values->begin() + this->to; }

private:
	const std::vector<int32_t> *values;
	size_t from;
	size_t to;
};

int main()
{
	std::vector<int32_t> lines = {10, 20, 30, 40};
	auto adapter = BackwardsView{lines, lines.begin() + 3};
	std::vector<int32_t> seen;
	for (int32_t line : adapter) seen.push_back(line);
	if (seen != std::vector<int32_t>{30, 20, 10}) return 1;
	if (!std::ranges::equal(BackwardsView(lines, lines.begin() + 2), std::vector<int32_t>{20, 10})) return 2;

	Window window(lines, 1, 3);
	if (window.empty() || window.size() != 2 || window.front() != 20 || window.back() != 30 || window[1] != 30) return 3;
	Window none(lines, 2, 2);
	if (!none.empty() || none) return 4;
	return 0;
}
