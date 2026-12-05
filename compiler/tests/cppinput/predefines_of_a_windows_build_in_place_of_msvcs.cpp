// A Windows build of a compiler other than MSVC (OpenTTD's, MinGW-w64's clang): --convert-predefines gives that
// compiler's predefined macros in place of MSVC's, and the build's own -D flags with them, as it does for Linux.
#if defined(_MSC_VER)
int compiler() { return 1; }
#elif defined(__MINGW64__)
int compiler() { return 2; }
#else
int compiler() { return 3; }
#endif

#ifdef WITH_ZLIB
int compressed() { return 1; }
#else
int compressed() { return 0; }
#endif

int main()
{
  return compiler() == 2 && compressed() == 1 ? 0 : 1;
}
