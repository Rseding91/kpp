// cppinput: a string or character literal keeps its text, a std name in it too. The converter's text pass, which renames
// the std names of text the parser never tokenized (a macro's expansion, another branch of an #if), skips literals, as
// the token pass never looks into one; a comment's apostrophe starts none. Until 2026-12-01 a literal's vector was
// written Vector and is_same's value isSame, so the program held other text, silently.
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <vector>

// It's a comment: the macro's std::vector is renamed, as before.
#define SIZE_OF_VECTOR(T) (sizeof(std::vector<T>) > 0 ? 1 : 0)
#define NAME_OF_VECTOR "std::vector"

int main()
{
	int failures = 0;
	int million = 1'000'000;
	const char *names = "std::vector<int> and std::is_same<int, int>::value";
	const char *raw = R"x(std::vector "<int>")x";
	char quote = '"';
	const char *name = NAME_OF_VECTOR;
	if (std::strlen(names) != 50 || names[5] != 'v' || names[28] != '_') ++failures;
	if (std::strlen(raw) != 19 || raw[5] != 'v') ++failures;
	if (quote != 34 || million != 1000000) ++failures;
	if (std::strlen(name) != 11 || name[5] != 'v') ++failures;
	if (SIZE_OF_VECTOR(int) != 1 || !std::is_same<int, int>::value) ++failures;
	return failures;
}
