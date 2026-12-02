// A source file's own declaration of a function that the program defines nowhere with its parameters, and that the
// file never names again, goes: C++ sees it in that translation unit only, where nothing calls it (a call would not
// link), and in kpp every file would see it beside the program's function of its name. OpenTTD's dedicated_v.cpp
// declares `extern bool SafeLoad(..., struct LoadFilter *lf = nullptr);`, which openttd.cpp defines with a
// std::shared_ptr<LoadFilter>: openttd.cpp's two calls were ambiguous between the two.
#include <memory>
#include <string>

extern bool Load(const std::string &name, int *filter = nullptr);
extern int LoadedLength(const std::string &name);

int main()
{
	return LoadedLength("abc") == 3 ? 0 : 1;
}
