/* A table its one includer compiles with the name macros the headers it includes before it leave defined: GetString,
 * stdafx.h's. */
struct NamedHelper : Helper
{
	int GetName(int index) const override { return GetString(index); }
};
