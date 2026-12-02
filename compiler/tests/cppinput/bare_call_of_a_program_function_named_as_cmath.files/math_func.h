#pragma once

/** OpenTTD's core/math_func.hpp: the absolute value of a value of any type with < and unary -. */
template <typename T>
constexpr T abs(const T a)
{
	return (a < static_cast<T>(0)) ? -a : a;
}

namespace Grid
{
	/** The grid's multiple of 8 at or below v, not the nearest integer. */
	inline int round(int v) { return v / 8 * 8; }
}
