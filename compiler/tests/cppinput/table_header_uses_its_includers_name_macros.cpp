// A header that one source file includes is compiled with the name macros of the headers that file includes before it,
// as with its function-like ones (table_header_uses_its_includers_macros): OpenTTD's table/newgrf_debug_data.h, which
// newgrf_debug_gui.cpp includes after stdafx.h, whose `#define GetString OTTD_GetString` on macOS renames the program's
// GetString (the SDK declares one of its own), called it as GetString: 12 "'GetString' is not declared".
#include "stdafx.h"
#include "strings_func.h"

int GetString(int id) { return id * 2; }

struct Helper
{
	virtual int GetName(int index) const = 0;
};

#include "table/names.h"

int main()
{
	NamedHelper helper;
	return helper.GetName(21) == 42 ? 0 : 1;
}
