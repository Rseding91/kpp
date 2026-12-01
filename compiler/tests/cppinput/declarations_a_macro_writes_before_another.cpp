// cppinput: the declarations that a macro's uses write stay where a declaration after the uses goes or changes. The parser
// reads such uses as specifiers of the declaration after them, and its removal took them along: OpenTTD's command headers
// lost 44 of their 146 `DEF_CMD_TRAIT(...)` lines, each a `template <> struct CommandTraits<...> { ... };`, with the
// forward declaration of a callback after them (depot_cmd.h's `void CcCloneVehicle(...);`), silently. A source file's
// static after one is written private, its static gone (newgrf_storage.cpp's `static std::set<...>
// *_changed_storage_arrays` after INSTANTIATE_POOL_METHODS(PersistentStorage) stayed a global static).
#include "build_cmd.h"

#define DEFINE_COUNTER(name_) int name_##Count() { return 7; }

DEFINE_COUNTER(Build)
static int _built = 0;

int CmdBuild(int x) { return x + 1; }
int CmdRemove(int x) { return x - 1; }

void CcBuild(int result, int tile)
{
	_built = result + tile;
}

int main()
{
	CcBuild(2, 3);
	return _built == 5 && BuildCount() == 7 && Traits<1>::proc(1) == 2 && Traits<2>::proc(1) == 0 && Traits<2>::number == 2 ? 0 : 1;
}
