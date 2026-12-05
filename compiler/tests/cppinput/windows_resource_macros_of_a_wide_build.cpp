// winuser.h's MAKEINTRESOURCE and DialogBox in a build that defines UNICODE (OpenTTD's Windows build; this case's
// conversion is told so by windows_resource_macros_of_a_wide_build.options, `--convert-define UNICODE`): winuser.h has
// MAKEINTRESOURCEW and DialogBoxW there, a wide resource name and DialogBoxParamW, and the converter writes them so, where
// the game's narrow build has the A ones (windows_word_locale_and_resource_macros). (The types and the two forms of
// DialogBoxParam stand in for windows.h's.)
typedef unsigned short WORD;
typedef unsigned long long ULONG_PTR;
typedef char* LPSTR;
typedef wchar_t* LPWSTR;

long long DialogBoxParamA(void*, LPSTR resource, void*, void*, long long)
{
  return -(long long)(ULONG_PTR)resource;
}

long long DialogBoxParamW(void*, LPWSTR resource, void*, void*, long long parameter)
{
  return (long long)(ULONG_PTR)resource + parameter;
}

int main()
{
  LPWSTR name = MAKEINTRESOURCE(101);
  if ((ULONG_PTR)name != 101)
    return 1;
  return DialogBox(nullptr, MAKEINTRESOURCE(100), nullptr, nullptr) == 100 ? 0 : 2;
}
