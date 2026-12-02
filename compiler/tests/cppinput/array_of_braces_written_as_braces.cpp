// cppinput: `std::array<T, N>({...})`, a copy of the array that the braces make (OpenTTD's strings_func.h, MakeParameters:
// `return std::array<StringParameter, sizeof...(args)>({std::forward<StringParameter>(args)...});`): written as the array's
// own braces, `std::Array<T, N>{{...}}`, where kpp would have an argument's braces name their type, which differs in each
// instance of the template
#include <array>
#include <utility>

struct Parameter
{
  Parameter(int v) : value(v) {}
  int value;
};

template <typename... Args>
auto makeParameters(Args &&... args)
{
  return std::array<Parameter, sizeof...(args)>({std::forward<Parameter>(args)...});
}

int main()
{
  auto one = makeParameters(4);
  auto three = makeParameters(1, 2, 3);
  std::array<int, 3> plain = std::array<int, 3>({7, 8, 9});
  return one[0].value == 4 && three[2].value == 3 && three.size() == 3 && plain[1] == 8 ? 0 : 1;
}
