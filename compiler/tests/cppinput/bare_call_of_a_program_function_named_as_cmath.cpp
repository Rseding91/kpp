// cppinput: a bare call of a name <cmath> declares (abs, floor, round, ...) is written std:: as the library's, except
// where the program declares a function of that name in a namespace around the call, which C++'s unqualified lookup
// finds, in another file too: OpenTTD's core/math_func.hpp declares `template <typename T> constexpr T abs(const T a)` in
// the global namespace, which `abs(money)` of its OverflowSafeInt calls. Until 2026-12-02 a global one was not seen
// (a named namespace's was, Grid's round here): `abs(money)` was written std::abs, which takes no Money ("a call that
// did not resolve"), and so an int's and a double's, the library's as C++'s are.
#include <cmath>
#include <cstdlib>
#include "math_func.h"

class Money
{
public:
	constexpr explicit Money(long long v) : value(v) {}
	constexpr Money operator-() const { return Money(-this->value); }
	constexpr bool operator<(const Money &other) const { return this->value < other.value; }
	long long value;
};

namespace Grid
{
	int Snap(int v) { return round(v); }
}

int main()
{
	int failures = 0;
	if (abs(Money(-5)).value != 5) ++failures;
	if (abs(-3) != 3 || abs(-2.5) != 2.5) ++failures;
	if (Grid::Snap(13) != 8) ++failures;
	if (std::round(2.6) != 3.0 || floor(2.6) != 2.0) ++failures;
	return failures;
}
