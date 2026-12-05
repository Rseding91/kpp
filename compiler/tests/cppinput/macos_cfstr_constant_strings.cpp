// cppinput: CoreFoundation's CFSTR("text") on macOS (--convert-platform mac), a CFStringRef of a literal, is CFString.h's
// function __CFStringMakeConstantString where clang's builtin is not: the same immortal string for the same text each
// call. The C import has no function-like macro: OpenTTD's font_osx.cpp, `CFSTR("en")`, "'CFSTR' is not declared".
// corefoundation.h here stands for the SDK's header, which a converted program would import, as cppinput runs on
// Windows too.
#include "corefoundation.h"

int main()
{
	CFStringRef english = CFSTR("en");
	CFStringRef again = CFSTR("en");
	CFStringRef chinese = CFSTR("zh-" "Hans");
	int failures = 0;
	if (english != again || english == chinese) ++failures;
	if (!sameText(english->text, "en") || !sameText(chinese->text, "zh-Hans")) ++failures;
	return failures;
}
