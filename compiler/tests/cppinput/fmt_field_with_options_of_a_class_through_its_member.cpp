// cppinput: a field with options of a class whose {fmt} formatter writes a member's value through that value's own
// formatter (OpenTTD's core/format.hpp: `parent::format(t.base(), ctx)` for every ConvertibleThroughBase type) is that
// value's field: `{:x}` of a TileIndex is hex(tile.base()), as fmt writes it, the member's kind the argument the instance
// gives its class's parameter (through aliases and an alias template), and the argument put in parentheses where a
// member call may not follow it as it is (a cast). A field whose options a class's text writes (`{}`, `{:>4}`) stays the
// class's, its appendTo. Until 2026-12-01 such a field was hex(tile), which no std::hex takes (OpenTTD's LandInfoWindow,
// LogCommandExecution, the desync log's company and client, GetStringWithArgs, AddGRFString), and a width or a sign left
// the call as it was, which kpp does not declare.
#include <concepts>
#include <cstdint>
#include <string>

template <typename T>
concept ConvertibleThroughBase = requires(T const a) {
	typename T::BaseType;
	{ a.base() } noexcept -> std::convertible_to<int64_t>;
};

template <typename TBaseType, typename TTag>
struct Typedef {
	using BaseType = TBaseType;

	constexpr Typedef() = default;
	constexpr explicit Typedef(const TBaseType &value) : value(value) {}

	constexpr BaseType base() const noexcept { return this->value; }
private:
	TBaseType value{};
};

struct DestinationID {
	using BaseType = uint16_t;
	BaseType value = 0;

	constexpr BaseType base() const noexcept { return this->value; }
};

template <ConvertibleThroughBase T, typename Char>
struct fmt::formatter<T, Char> : fmt::formatter<typename T::BaseType> {
	using underlying_type = typename T::BaseType;
	using parent = typename fmt::formatter<underlying_type>;

	constexpr fmt::format_parse_context::iterator parse(fmt::format_parse_context &ctx) { return parent::parse(ctx); }
	fmt::format_context::iterator format(const T &t, fmt::format_context &ctx) const { return parent::format(t.base(), ctx); }
};

using TileIndex = Typedef<uint32_t, struct TileIndexTag>;
using Date = Typedef<int32_t, struct DateTag>;
template <typename T>
using Small = Typedef<T, struct SmallTag>;
using Flags = Small<uint8_t>;

struct Holder {
	TileIndex tile;
};

TileIndex MakeTile(uint32_t raw)
{
	return TileIndex(raw * 2);
}

int main()
{
	TileIndex tile(42);
	uint32_t raw = 0xBEEF;
	Holder holder{TileIndex(255)};
	Holder *pointer = &holder;
	DestinationID destination;
	destination.value = 7;
	Date date(7);
	Flags flags(10);
	int failures = 0;
	if (fmt::format("{:x}", tile) != "2a") ++failures;
	if (fmt::format("{:08X}", (TileIndex)raw) != "0000BEEF") ++failures;
	if (fmt::format("{:5}|", tile) != "   42|") ++failures;
	if (fmt::format("{:#x} {:x}", pointer->tile, MakeTile(8)) != "0xff 10") ++failures;
	if (fmt::format("{:x} {:X} {:+}", destination, flags, date) != "7 A +7") ++failures;
	if (fmt::format("{} {:>4}|", tile, tile) != "42   42|") ++failures;
	return failures;
}
