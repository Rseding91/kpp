// cppinput: a {fmt} field of a char with an integer presentation type (`{:02X}`, `{:x}`, `{:o}`, `{:d}`) is the char's
// number as an unsigned char, as {fmt} writes it (format.h: "char is formatted as unsigned char for consistency across
// platforms"): `{:02X}` of '\xC3' is C3, `{:d}` of it 195. OpenTTD escapes a search text's characters with
// `format_append(url, "%{:02X}", search)` (network_content_gui.cpp) and reports a byte with GrfMsg's `'{:02X}'`
// (newgrf_act14.cpp). Until 2026-12-02 such a call was left as it is (counted), an error in kpp.
#include <string>

std::string last;

void Record(std::string &&message) { last = message; }

#define Report(format_string, ...) Record(fmt::format(FMT_STRING(format_string) __VA_OPT__(,) __VA_ARGS__))

template <class... Args>
void format_append(std::string &out, fmt::format_string<Args...> &&fmt, Args&&... args)
{
	fmt::format_to(std::back_inserter(out), std::forward<decltype(fmt)>(fmt), std::forward<decltype(args)>(args)...);
}

int main()
{
	char space = ' ';
	char high = '\xC3';
	int failures = 0;
	if (fmt::format("{:02X}|{:x}|{:o}|{:d}", space, high, space, high) != "20|c3|40|195") ++failures;
	std::string text = "a&b";
	std::string url = "q=";
	for (char search : text) {
		if (static_cast<unsigned char>(search) < 0x30) {
			format_append(url, "%{:02X}", search);
		} else {
			url.push_back(search);
		}
	}
	if (url != "q=a%26b") ++failures;
	Report("unexpected value '{:02X}'", high);
	if (last != "unexpected value 'C3'") ++failures;
	return failures;
}
