// The Windows version a C++ source gives the Windows headers before it includes them, as OpenTTD's stdafx.h does: the
// import's (`extern "C" define`), whose constants then have the source's values, and whose declarations and layouts are
// that version's. It was a constant of the program's, a second _WIN32_WINNT beside the import's ("'_WIN32_WINNT' is
// declared here and in the imported C headers"), and the import had the headers' default version. (A case of a directory,
// so that its c-imports.kpp is built with it; it runs on Windows alone.)
#define NTDDI_VERSION NTDDI_WIN7
#define _WIN32_WINNT 0x0601 // _WIN32_WINNT_WIN7
#include <windows.h>

int main()
{
  return _WIN32_WINNT == 0x0601 && NTDDI_VERSION == NTDDI_WIN7 ? 0 : 1;
}
