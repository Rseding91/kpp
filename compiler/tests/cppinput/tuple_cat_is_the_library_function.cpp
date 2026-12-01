// cppinput: C++'s tuple_cat is the library's tupleCat, a Tuple of the elements of tuple-like values in order, and
// apply calls a function with a tuple's elements. As OpenTTD's command_func.h, which calls a command's function with
// its flags before its arguments: `std::apply(proc, std::tuple_cat(std::make_tuple(flags), args))`.
#include <tuple>

static int Build(int flags, int tile, bool fast)
{
	return flags * 100 + tile * 10 + (fast ? 1 : 0);
}

int main()
{
	std::tuple<int, bool> args(4, true);
	auto all = std::tuple_cat(std::make_tuple(3), args);
	static_assert(std::tuple_size_v<decltype(all)> == 3);
	return std::apply(Build, all) == 341 ? 0 : 1;
}
