// A std::visit of a variant the converter cannot tell (a member read through a range-for's `const auto &` over a
// std::span) stays as written, the stdlib's visit, which asks the union for index(), get<I>() and its number of
// alternatives, `size`: the union has them, which std::variant_size_v and std::get<I> of it read too. Until
// 2026-12-02 it had index() alone, and the visit was "the constexpr variable count is no constant" (OpenTTD's
// strings.cpp: `for (const auto &param : params) std::visit(v, param.data);`, and three more).
#include <cstdint>
#include <span>
#include <string>
#include <variant>
#include <vector>

using Data = std::variant<std::monostate, uint64_t, std::string>;

struct Parameter {
	Data data;
};

struct Summer {
	uint64_t total = 0;
	void operator()(const std::monostate &) { this->total += 1000; }
	void operator()(const uint64_t &value) { this->total += value; }
	void operator()(const std::string &text) { this->total += text.size() * 10; }
};

static uint64_t Sum(std::span<const Parameter> parameters)
{
	Summer summer;
	for (const auto &parameter : parameters) {
		std::visit(summer, parameter.data);
	}
	return summer.total;
}

int main()
{
	std::vector<Parameter> parameters(3);
	parameters[1].data = uint64_t{5};
	parameters[2].data = std::string("abc");
	if (std::variant_size_v<Data> != 3) return 2;
	return Sum(parameters) == 1035 ? 0 : 1;
}
