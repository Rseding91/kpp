// minwindef.h's MAKEWORD, winnt.h's MAKELCID and winuser.h's MAKEINTRESOURCE and DialogBox, which OpenTTD's Windows code
// uses (WSAStartup's version, its locale ids, its crash dialog's resource): the C import takes no function-like macro,
// so the conversion writes each use as the header defines it, MAKEINTRESOURCE and DialogBox in their narrow forms in a
// build without UNICODE, the game's (windows_resource_macros_of_a_wide_build has the wide ones). They were undeclared.
// (The types and DialogBoxParamA stand in for windows.h's.)
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned long DWORD;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long DWORD_PTR;
typedef char* LPSTR;

long long DialogBoxParamA(void* instance, LPSTR resource, void* parent, void* function, long long parameter)
{
  return instance == nullptr && parent == nullptr && function == nullptr ? (long long)(ULONG_PTR)resource + parameter : -1;
}

int main()
{
  if (MAKEWORD(2, 0) != 2 || MAKEWORD(0x102, 3) != 0x302)
    return 1;
  if (MAKELCID(0x0409, 0) != 0x0409 || MAKELCID(0x10409, 1) != 0x10409)
    return 2;
  if ((ULONG_PTR)MAKEINTRESOURCE(100) != 100 || (ULONG_PTR)MAKEINTRESOURCE(0x10064) != 100)
    return 3;
  return DialogBox(nullptr, MAKEINTRESOURCE(100), nullptr, nullptr) == 100 ? 0 : 4;
}
