// cppinput: a std::list's and a std::forward_list's remove_if is the library's removeIf, where the declarations say the
// object is one: a member, a local of an alias, through a pointer. As OpenTTD's ini_load.cpp, `this->items.remove_if(
// [&name](const IniItem &item) { return item.name == name; })` of a `std::list<IniItem> items`. A class of the program
// keeps its own remove_if (Pool's).
#include <forward_list>
#include <list>

using Numbers = std::list<int>;

struct Pool {
	int removed = 0;

	template <typename F>
	void remove_if(F f)
	{
		if (f(1)) ++this->removed;
	}
};

struct Group {
	std::list<int> items;

	void RemoveOdd()
	{
		this->items.remove_if([](int i) { return i % 2 != 0; });
	}
};

int main()
{
	Group group;
	for (int i = 1; i <= 4; ++i) group.items.push_back(i);
	group.RemoveOdd();
	Numbers numbers;
	numbers.push_back(5);
	numbers.push_back(6);
	Numbers *pointer = &numbers;
	pointer->remove_if([](int i) { return i == 6; });
	std::forward_list<int> forward;
	forward.push_front(9);
	forward.push_front(8);
	forward.remove_if([](int i) { return i == 8; });
	Pool pool;
	pool.remove_if([](int i) { return i == 1; });
	int failures = 0;
	if (group.items.size() != 2) ++failures;
	if (numbers.size() != 1) ++failures;
	if (forward.front() != 9) ++failures;
	if (pool.removed != 1) ++failures;
	return failures;
}
