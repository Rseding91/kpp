// cppinput: a {fmt} format of literals and string macros (OpenTTD's string_type.h `#define NBSP "\u00a0"` and `#define
// LRM "\u200e"`; strings.cpp's `fmt::format_to(builder.back_inserter(), NBSP "{}B", ...)`, console_gui.cpp's
// `IConsolePrint(CC_COMMAND, LRM "] {}", ...)`) is the text they join, as a printf's format is. Until 2026-12-02 such a
// call was left as it is (a format chosen at run time), and a call of the program's format functions had its format
// written fmt::runtime(format), an error in kpp.
#include <string>

#define NBSP "\u00a0"
#define LRM "\u200e"
#define UNIT "B"

template <class... Args>
void format_append(std::string &out, fmt::format_string<Args...> &&fmt, Args&&... args)
{
	fmt::format_to(std::back_inserter(out), std::forward<decltype(fmt)>(fmt), std::forward<decltype(args)>(args)...);
}

int main()
{
	int failures = 0;
	if (fmt::format("{}" NBSP "{}" UNIT, 12, "Ki") != "12\u00a0KiB") ++failures;
	if (fmt::format(LRM "] {}", "help") != "\u200e] help") ++failures;
	std::string line;
	format_append(line, LRM "] {}", "help");
	if (line != "\u200e] help") ++failures;
	std::string built;
	fmt::format_to(std::back_inserter(built), NBSP "{}B", "Mi");
	if (built != "\u00a0MiB") ++failures;
	return failures;
}
