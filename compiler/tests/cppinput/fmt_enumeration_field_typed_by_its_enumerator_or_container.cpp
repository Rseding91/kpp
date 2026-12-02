// cppinput: an enumeration's fmt `{}` is its number, as OpenTTD's formatter for enumerations writes it
// (core/format.hpp), also where the parse leaves the field's type to the converter: an enumerator named
// (`CanalFeature::End`, `NUM_AIRPORTS_PER_GRF`), a member through a range-for's variable over a pointer's container
// (newgrf_storage.cpp's `for (auto &it : *_changed_storage_arrays)`), and an element of a class template derived
// from a std::array of its parameter, also through an alias template whose class derives from its parameter (debug.cpp's
// `EnumIndexArray<Severity, Facility, Facility::End> _debug_level`, `EnumClassIndexContainer<std::array<T, N>, Index>`), and
// std::max of them (console_cmds.cpp's `std::max(ZoomLevel::Min, _settings_client.gui.zoom_min)`).
// Until 2026-12-01 these were written as they are, and kpp printed the enumerator's name ("max End").
#include <string>
#include <set>
#include <array>
#include <algorithm>

enum class Kind : uint8_t { Rail, Road, Water, End };
enum Pieces : uint8_t { PIECE_A, PIECE_B, NUM_PIECES };

struct Storage
{
  Kind feature = Kind::Road;
};

template <class Tvalue, class Tindex, Tindex Tend_value = Tindex{}>
class IndexArray : public std::array<Tvalue, static_cast<size_t>(Tend_value)> {
  using Base = std::array<Tvalue, static_cast<size_t>(Tend_value)>;
public:
  inline constexpr typename Base::reference operator[](Tindex pos) { return this->Base::operator[](static_cast<size_t>(pos)); }
};

template <typename Container, typename Index>
class IndexContainer : public Container {
public:
  typename Container::reference operator[](const Index &pos) { return this->Container::operator[](static_cast<size_t>(pos)); }
};

template <typename T, typename Index, Index N>
using IndexedArray = IndexContainer<std::array<T, static_cast<size_t>(N)>, Index>;

static std::set<Storage *> *changed = new std::set<Storage *>;
IndexArray<Kind, Pieces, NUM_PIECES> levels;
IndexedArray<Kind, Pieces, NUM_PIECES> severities;

int main()
{
  Storage s;
  changed->insert(&s);
  int failures = 0;
  if (fmt::format("max {}", Kind::End) != "max 3") ++failures;
  if (fmt::format(">= {}", NUM_PIECES) != ">= 2") ++failures;
  for (auto &it : *changed)
    if (fmt::format("feature {}", it->feature) != "feature 1") ++failures;
  levels[PIECE_B] = Kind::Water;
  if (fmt::format("{}", levels[PIECE_B]) != "2") ++failures;
  severities[PIECE_A] = Kind::Road;
  if (fmt::format("{}={}", NUM_PIECES, severities[PIECE_A]) != "2=1") ++failures;
  if (fmt::format("highest {}", std::max(Kind::Rail, levels[PIECE_B])) != "highest 2") ++failures;
  return failures;
}
