// cppinput: an iterator class's member types taken from a parameter of its template, the iterator it wraps
// (`typename Titer::value_type`, as OpenTTD's AlternatingIterator<Titer> has them), are std::IteratorTraits's, as std
// names a pointer's: kpp's std::Vector and std::Span iterate with pointers, which have no member types (libstdc++'s
// iterators are classes that have them). OpenTTD's test of AlternatingIterator over a std::span's iterators did not
// compile: its value_type and reference were unknown. (A parameter named as std names iterators, InputIt or Iter, was
// already, whatever its class; Titer is OpenTTD's way of naming one.)
#include <algorithm>
#include <iterator>
#include <vector>

/** An iterator that takes a range's elements from its end. */
template <typename Titer>
class Backwards {
public:
	using value_type = typename Titer::value_type;
	using difference_type = std::ptrdiff_t;
	using iterator_category = std::forward_iterator_tag;
	using pointer = typename Titer::pointer;
	using reference = typename Titer::reference;

	Backwards() = default;
	Backwards(Titer at) : at(at) {}

	bool operator==(const Backwards &other) const { return this->at == other.at; }
	reference operator*() const { return *std::prev(this->at); }
	Backwards &operator++()
	{
		--this->at;
		return *this;
	}

private:
	Titer at;
};

/** The sum of a range's elements, in the iterator's element type. */
template <typename Titer>
typename Backwards<Titer>::value_type Sum(Backwards<Titer> first, Backwards<Titer> last)
{
	typename Backwards<Titer>::value_type sum{};
	for (; !(first == last); ++first) sum += *first;
	return sum;
}

int main()
{
	std::vector<int> numbers{1, 2, 3, 4};
	const std::vector<int> expected{4, 3, 2, 1};
	Backwards<std::vector<int>::iterator> first{numbers.end()}, last{numbers.begin()};
	int failures = 0;
	if (!std::equal(first, last, expected.begin())) ++failures;
	if (Sum(first, last) != 10) ++failures;
	*first = 40; // the vector's last element
	if (numbers.back() != 40) ++failures;
	return failures;
}
