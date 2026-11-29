// cppinput: a function a source file defines beside a `static` one of the same name, or one of an anonymous namespace,
// is written private too when no other file names it: the static one is private (design.md 15), which hides a global
// name of its spelling in its file, where C++ overloads the two in one scope (Unreal's UnrealNames.cpp: `template<class
// CharType> uint64 GenerateLowerCaseHash(const CharType* Str, uint32 Len)` beside `static uint64
// GenerateLowerCaseHash(FNameStringView Name)`, which calls it)
struct View
{
  const char* text;
  int length;
};

template <class T>
int bytes(const T* items, int count)
{
  return items ? int(sizeof(T)) * count : 0;
}

static int bytes(View view)
{
  return bytes(view.text, view.length);
}

int twice(int x)
{
  return x * 2;
}

namespace
{
int twice(int x, int y)
{
  return twice(x) + twice(y);
}
}

int main()
{
  const int numbers[3] = {1, 2, 3};
  return bytes(View{"abc", 3}) == 3 && bytes(numbers, 3) == 12 && twice(1, 2) == 6 ? 0 : 1;
}
