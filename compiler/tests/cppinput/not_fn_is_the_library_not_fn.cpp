// cppinput: std::not_fn is the library's std::notFn: OpenTTD's window_gui.h AllEqual, `return std::adjacent_find(begin,
// end, std::not_fn(pred)) == end;`. Until 2026-12-02 the library had no notFn and the converter wrote the bare
// not_fn, "'not_fn' is not declared".
#include <algorithm>
#include <functional>
#include <vector>

template <class It, class Pred>
inline bool AllEqual(It begin, It end, Pred pred)
{
	return std::adjacent_find(begin, end, std::not_fn(pred)) == end;
}

static bool SameParity(int a, int b)
{
	return a % 2 == b % 2;
}

int main()
{
	std::vector<int> even = {2, 8, 4};
	std::vector<int> mixed = {2, 8, 5};
	int failures = 0;
	if (!AllEqual(even.begin(), even.end(), SameParity)) ++failures;
	if (AllEqual(mixed.begin(), mixed.end(), SameParity)) ++failures;
	if (std::not_fn([](int v) { return v > 3; })(5)) ++failures;
	return failures;
}
