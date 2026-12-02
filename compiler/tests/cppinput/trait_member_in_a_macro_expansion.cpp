// cppinput: a macro's expansion, which the converter writes as text, names a trait's member type or value as the token
// pass has them: enable_if's `::type` is the library's EnableIf itself, so are conditional's, make_unsigned's and
// underlying_type's their classes', and is_enum's and is_pointer's `::value` their variables, isEnum and isPointer
// (OpenTTD's DECLARE_ENUM_AS_ADDABLE, core/enum_type.hpp). Until 2026-12-01 an expansion kept `::type`, which the
// library's EnableIf and Conditional do not have (make_unsigned and underlying_type were no name at all): the operator
// template was viable for no argument, so `WID_TAB_FIRST + Tab::Info` met no operator, and Probe(Tab::Cargo) took its
// fallback, silently.
#include <type_traits>

enum class Tab : unsigned char { General, Cargo, Info };

#define DECLARE_ENUM_AS_ADDABLE(EnumType) \
	template <typename OtherEnumType, typename = typename std::enable_if<std::is_enum_v<OtherEnumType>, OtherEnumType>::type> \
	constexpr OtherEnumType operator +(OtherEnumType m1, EnumType m2) { \
		return static_cast<OtherEnumType>(static_cast<typename std::underlying_type<OtherEnumType>::type>(m1) + static_cast<typename std::underlying_type<EnumType>::type>(m2)); \
	}

DECLARE_ENUM_AS_ADDABLE(Tab)

enum Widgets : int { WID_TITLE, WID_TAB_FIRST };

#define DECLARE_PROBES \
	template <typename T, typename = typename std::enable_if<std::is_enum<T>::value, T>::type> \
	constexpr int Probe(T) { return 1; } \
	constexpr int Probe(...) { return 2; } \
	template <typename T> \
	constexpr int Width() { return sizeof(typename std::make_unsigned<T>::type) * (std::is_pointer<T *>::value ? 1 : 100); } \
	template <typename T> \
	using Pick = typename std::conditional<std::is_signed<T>::value, long long, unsigned>::type;

DECLARE_PROBES

int main()
{
	int failures = 0;
	Widgets tab = WID_TAB_FIRST + Tab::Info;
	if (tab != 3) ++failures;
	if (Probe(Tab::Cargo) != 1 || Probe(5) != 2) ++failures;
	if (Width<int>() != 4) ++failures;
	if (sizeof(Pick<int>) != 8 || sizeof(Pick<unsigned>) != 4) ++failures;
	return failures;
}
