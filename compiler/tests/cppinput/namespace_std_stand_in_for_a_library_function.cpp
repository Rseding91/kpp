// cppinput: the program's own namespace std holding a stand-in for a library function (OpenTTD's bitmath_func.hpp:
// `namespace std { template <typename T> ... byteswap(T x) noexcept {...} }`, "remove once we build with C++23"):
// kpp's std is the library's, which a program does not add to, so the block goes and the library's std::byteswap stands
#include <cstdint>
#include <type_traits>

namespace std {
	/**
	 * Custom implementation of std::byteswap.
	 * @param x the variable to bitswap
	 * @return the bitswapped value.
	 */
	template <typename T>
	[[nodiscard]] constexpr enable_if_t<is_integral_v<T>, T> byteswap(T x) noexcept
	{
		if constexpr (sizeof(T) == 1) return x;
		if constexpr (sizeof(T) == 2) return (x >> 8) | (x << 8);
		if constexpr (sizeof(T) == 4) return ((x >> 24) & 0xFF) | ((x >> 8) & 0xFF00) | ((x << 8) & 0xFF0000) | ((x << 24) & 0xFF000000);
	}
}

int main()
{
	uint16_t a = 0x1234;
	uint32_t b = 0x12345678;
	return std::byteswap(a) == 0x3412 && std::byteswap(b) == 0x78563412 ? 0 : 1;
}
