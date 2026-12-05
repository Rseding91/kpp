/* A C library converted for Windows is clang-cl's C build, MSVC's predefines (cLibraryDefines): --convert-predefines
   with --convert-platform windows is another compiler's C++ build (OpenTTD's, MinGW-w64's clang), which that C build
   does not take, so the conversion is an error, not the library's MSVC build whatever the file says (_MSC_VER defined
   here, which the file leaves undefined). */
#if defined(_MSC_VER)
int compiler(void) { return 1; }
#else
int compiler(void) { return 2; }
#endif

int main(void)
{
  return compiler() == 2 ? 0 : 1;
}
