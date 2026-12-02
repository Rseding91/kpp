// cppinput: a definition whose body moves into its class (a header and its source converted into one file) takes
// along what the conversion writes before its first token: the namespace that a source file's using-directive that
// goes qualifies its return type with (`FAllocator& FAllocator::operator=`), and a converting constructor's `implicit`.
// Until 2026-12-02 both stayed behind, `UE::Geometry::` and `implicit UE::Geometry::` before the next declaration
// (Unreal's GeometryCore: UVSpaceAllocator.cpp).
#include "a_definition_moved_into_its_class_takes_what_qualifies_it.h"

using namespace UE::Geometry;

FAllocator::FAllocator(int InWidth) : Width(InWidth) {}

// One more than the other's width, to tell it from a copy
FAllocator& FAllocator::operator=(const FAllocator& Other)
{
	if (&Other == this)
	{
		return *this;
	}
	Width = Other.Width + 1;
	return *this;
}

int main()
{
	FAllocator A(1), B(5);
	A = B;
	return A.Width == 6 ? 0 : 1;
}
