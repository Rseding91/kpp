// cppinput: a wide string view, as OpenTTD's Windows code takes one (win32.cpp's FS2OTTD, font_win32.cpp's
// EFCParam::Add, which looks for one in a vector of wide strings and adds it), is the library's: made of a wide string,
// a wide array and a pointer with a count; its length and substr, and a wide string made of one.
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

static size_t Units(std::wstring_view name)
{
	return name.length();
}

struct Fonts {
	std::vector<std::wstring> fonts;

	bool Add(const std::wstring_view &font)
	{
		auto it = std::ranges::find(this->fonts, font);
		if (it != std::end(this->fonts)) return false;

		this->fonts.emplace_back(font);

		return true;
	}
};

int main()
{
	std::wstring owned = L"Arial";
	const wchar_t raw[] = L"Courier New";
	int failures = 0;
	if (Units(owned) != 5) ++failures;
	if (Units(raw) != 11) ++failures;
	if (Units(std::wstring_view(raw, 7)) != 7) ++failures;
	Fonts fonts;
	if (!fonts.Add(owned)) ++failures;
	if (!fonts.Add(raw)) ++failures;
	if (fonts.Add(L"Arial")) ++failures;
	if (fonts.fonts.size() != 2) ++failures;
	std::wstring_view view = raw;
	if (view.substr(0, 7) != L"Courier") ++failures;
	return failures;
}
