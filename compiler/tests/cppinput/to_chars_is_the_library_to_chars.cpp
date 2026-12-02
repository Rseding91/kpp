// cppinput: C++'s to_chars and to_chars_result (<charconv>) are the library's toChars and ToCharsResult: an integer
// written into a range of characters, the result's ptr one past the last character written and its ec errc() or the
// error. As OpenTTD writes numbers: string_builder.hpp's PutIntegerBase, `auto result = std::to_chars(buf.data(),
// buf.data() + buf.size(), value, base); if (result.ec != std::errc{}) return;` and `result.ptr - buf.data()`, of
// int32_t, uint32_t, int64_t and uint64_t, in base 10 and 16; a range too small is errc::value_too_large.
#include <array>
#include <charconv>
#include <cstdint>
#include <string_view>
#include <system_error>

template <class T>
std::string_view PutIntegerBase(std::array<char, 32> &buf, T value, int base)
{
	auto result = std::to_chars(buf.data(), buf.data() + buf.size(), value, base);
	if (result.ec != std::errc{}) return {};
	size_t len = result.ptr - buf.data();
	return {buf.data(), len};
}

int main()
{
	int failures = 0;
	std::array<char, 32> buf;
	if (PutIntegerBase<int32_t>(buf, -2147483647 - 1, 10) != "-2147483648") ++failures;
	if (PutIntegerBase<uint32_t>(buf, 3735928559u, 16) != "deadbeef") ++failures;
	if (PutIntegerBase<int64_t>(buf, -255, 16) != "-ff") ++failures;
	if (PutIntegerBase<uint64_t>(buf, 18446744073709551615ull, 10) != "18446744073709551615") ++failures;

	char small[2];
	std::to_chars_result over = std::to_chars(small, small + 2, 100);
	if (over.ec != std::errc::value_too_large || over.ptr != small + 2) ++failures;
	return failures;
}
