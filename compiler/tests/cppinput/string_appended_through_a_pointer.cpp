// cppinput: a std::string appended to through a pointer to it (`*path += name`) appends with <<, as one named itself
// does: kpp's String has no += (design.md 14). As OpenTTD's fios.cpp, `*_fios_path += item->name; *_fios_path +=
// PATHSEP;` of a `static std::string *_fios_path`.
#include <string>

struct Item {
	std::string name;
};

static std::string *_path = nullptr;

static void Enter(const Item *item)
{
	*_path += item->name;
	*_path += "/";
	(*_path) += 'x';
}

int main()
{
	std::string path = "root/";
	_path = &path;
	Item item{"sub"};
	Enter(&item);
	return path == "root/sub/x" ? 0 : 1;
}
