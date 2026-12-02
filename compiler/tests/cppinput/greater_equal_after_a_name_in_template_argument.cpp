// cppinput: `>=` in a template argument list after a name is a comparison, as C++ reads it (only `>` and `>>` end the
// list): RapidJSON's internal/meta.h, which Unreal's Json includes, derives IsMoreConst from
// `BoolType<IsConst<CT>::Value >= IsConst<T>::Value>`, whose argument the parser took as the type `IsConst<CT>::Value`
// at `>=`, which closed no list ("expected '{' in class (at '>')")
struct FalseType
{
  static const bool Value = false;
};
struct TrueType
{
  static const bool Value = true;
};
template <bool B> struct BoolType;
template <> struct BoolType<true> : TrueType {};
template <> struct BoolType<false> : FalseType {};

template <typename T> struct IsConst : FalseType {};
template <typename T> struct IsConst<const T> : TrueType {};

template <typename CT, typename T>
struct IsMoreConst : BoolType<IsConst<CT>::Value >= IsConst<T>::Value> {};

template <int N>
bool AtLeastTwo()
{
  return BoolType<N >= 2>::Value;
}

int main()
{
  return IsMoreConst<const int, int>::Value && IsMoreConst<int, int>::Value && !IsMoreConst<int, const int>::Value &&
                 AtLeastTwo<3>() && !AtLeastTwo<1>()
             ? 0
             : 1;
}
