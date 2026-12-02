// cppinput: std::make_signed_t<T> and `typename std::make_signed<T>::type` are the library's std::MakeSigned<T>, as
// make_unsigned's are its MakeUnsigned: OpenTTD's core/math_func.hpp ClampTo, `using BiggerSignedType = typename
// std::make_signed<BiggerType>::type;`. Until 2026-12-02 the library had no MakeSigned: "'make_signed' is not declared".
#include <algorithm>
#include <cstdint>
#include <limits>
#include <type_traits>

template <typename To, typename From>
constexpr To ClampTo(From value)
{
	using BiggerType = std::conditional_t<(sizeof(From) > sizeof(To)), From, To>;
	using BiggerSignedType = typename std::make_signed<BiggerType>::type;
	return static_cast<To>(std::clamp<BiggerSignedType>(value, std::numeric_limits<To>::lowest(), std::numeric_limits<To>::max()));
}

int main()
{
	std::make_signed_t<uint32_t> negative = -3;
	int failures = 0;
	if (ClampTo<uint8_t>(int64_t(-5)) != 0 || ClampTo<uint8_t>(int64_t(300)) != 255) ++failures;
	if (ClampTo<uint16_t>(int32_t(1000)) != 1000) ++failures;
	if (negative >= 0 || !std::is_same_v<std::make_signed_t<uint16_t>, int16_t>) ++failures;
	return failures;
}
