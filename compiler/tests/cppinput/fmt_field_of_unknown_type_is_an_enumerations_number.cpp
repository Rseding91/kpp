// cppinput: a {fmt} field of a value whose type the converter does not know is fmtText(value) where the program has a
// formatter of every enumeration (OpenTTD's core/format.hpp), which the conversion writes in that formatter's place: an
// enumeration's number, as the formatter writes it through its underlying type's, any other value as it is. A member
// function of a class template that returns its parameter (`slot.base()` of a Slot<Legacy>) is such a value. Until
// 2026-12-02 the field was the value as it is, and kpp printed an enumeration's name ("slot Fresh" where {fmt} wrote
// "slot 1").
#include <cstdint>
#include <string>
#include <type_traits>

template <typename E, typename Char> requires std::is_enum_v<E>
struct fmt::formatter<E, Char> : fmt::formatter<typename std::underlying_type_t<E>> {
	using underlying_type = typename std::underlying_type_t<E>;
	using parent = typename fmt::formatter<underlying_type>;

	constexpr fmt::format_parse_context::iterator parse(fmt::format_parse_context &ctx) { return parent::parse(ctx); }
	fmt::format_context::iterator format(const E &e, fmt::format_context &ctx) const { return parent::format(underlying_type(e), ctx); }
};

enum Legacy { Old, Fresh };
enum class Kind : uint8_t { Rail, Road, Water };

template <typename T>
struct Slot {
	T value{};

	T base() const { return this->value; }
};

int main()
{
	Slot<Legacy> slot;
	slot.value = Fresh;
	Slot<Kind> kind;
	kind.value = Kind::Water;
	Slot<std::string> label;
	label.value = "depot";
	Slot<int> count;
	count.value = -7;
	int failures = 0;
	if (fmt::format("slot {}", slot.base()) != "slot 1") ++failures;
	if (fmt::format("{} {} {}", label.base(), kind.base(), count.base()) != "depot 2 -7") ++failures;
	if (fmt::format("{:>3}|{:d}", kind.base(), slot.base()) != "  2|1") ++failures;
	return failures;
}
