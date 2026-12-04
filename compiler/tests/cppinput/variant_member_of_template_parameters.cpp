// A std::variant member whose alternatives are its class template's parameters (OpenTTD's TileIteratorWrapper, which
// the fork's kpp/patches/variant-packs.patch gives two iterator types): each such alternative is named after its
// parameter with Alternative after it. It was named as the parameter, and inside the union an alternative's name comes
// first, so its type was written `::Ta`, a global of that name: "'Ta' is not declared". A parameter in another
// alternative's type (`std::vector<T>`) is the parameter too.
#include <cstddef>
#include <variant>
#include <vector>

template <typename T>
concept Steppable = requires(const T s) { { *s } -> std::same_as<int>; };

struct Up {
	int v = 0;
	int operator*() const { return v; }
	Up &operator++() { ++v; return *this; }
	bool operator==(const Up &) const = default;
};

struct Down {
	int v = 10;
	int operator*() const { return v; }
	Down &operator++() { --v; return *this; }
	bool operator==(const Down &) const = default;
};

template <Steppable Ta, Steppable Tb>
class Either {
public:
	Either(const Steppable auto &s) : s(s) {}
	bool operator==(const Either &other) const { return this->s == other.s; }
	int operator*() const { return std::visit(deref{}, this->s); }
	Either &operator++() { std::visit(inc{}, this->s); return *this; }
	bool HoldsFirst() const { return std::holds_alternative<Ta>(this->s); }

private:
	std::variant<Ta, Tb> s;
	struct deref { int operator()(const auto &s) { return *s; } };
	struct inc { void operator()(auto &s) { ++s; } };
};

template <typename T>
struct OneOrMany {
	std::variant<T, std::vector<T>> items;
	size_t Count() const { return std::holds_alternative<T>(this->items) ? 1 : std::get<std::vector<T>>(this->items).size(); }
};

int main()
{
	Either<Up, Down> a{Up{}};
	Either<Up, Down> b{Down{}};
	++a;
	++a;
	++b;
	OneOrMany<int> one{5};
	OneOrMany<int> many{std::vector<int>{1, 2, 3}};
	return *a == 2 && *b == 9 && !(a == b) && a.HoldsFirst() && !b.HoldsFirst() && one.Count() == 1 && many.Count() == 3 ? 0 : 1;
}
