// cppinput: a function declared extern in a body is the program's function of that name, defined anywhere, and its
// declaration is one whatever its parameters' types are (an extern at block scope takes no initializer). OpenTTD's
// strings.cpp declares `extern void Win32SetCurrentLocaleName(std::string iso_code);` in a function on Windows, which
// win32.cpp defines: it was a variable whose initializer the conversion could not read ("expected ')' (at
// 'iso_code')"), and one of builtin parameters (sdl3_v.cpp's `extern void PostMainLoop();`) a private function of the
// file that nothing defined, which the call named.
#include <string>

int calls = 0;

int main()
{
	extern void SetLocaleName(std::string iso_code);
	extern void Count(int times);
	SetLocaleName("en_GB");
	Count(2);
	return calls == 3 ? 0 : 1;
}

void SetLocaleName(std::string iso_code)
{
	if (iso_code == "en_GB") ++calls;
}

void Count(int times)
{
	calls += times;
}
