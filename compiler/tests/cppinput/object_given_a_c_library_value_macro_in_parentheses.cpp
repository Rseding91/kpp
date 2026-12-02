// cppinput: a namespace-scope object given in parentheses a value macro of the C library (OpenTTD's graph_gui.cpp:
// `static const OverflowSafeInt64 INVALID_DATAPOINT(INT64_MAX);`): C++ preprocesses it into an object, and kpp's
// library declares the macro as a constant (clib/CLimits.kpp, CMath.kpp), where kpp reads `T f(a)` at namespace
// scope as a function. Until 2026-12-02 it was written as it was: "'INT64_MAX' is a variable, not a type".
#include <climits>
#include <cmath>
#include <cstdint>

class Money
{
public:
	explicit Money(int64_t v) : value(v) {}
	int64_t value;
};

struct Range
{
	int low, high;
	Range(int l, int h) : low(l), high(h) {}
};

static const Money INVALID(INT64_MAX);
static const Range FULL(INT_MIN, INT_MAX);
const Money NONE(INT64_MIN);
static const double LARGEST(HUGE_VAL);

int main()
{
	int failures = 0;
	if (INVALID.value != INT64_MAX || NONE.value != INT64_MIN) ++failures;
	if (FULL.low != INT_MIN || FULL.high != INT_MAX) ++failures;
	if (!(LARGEST > 1e308)) ++failures;
	return failures;
}
