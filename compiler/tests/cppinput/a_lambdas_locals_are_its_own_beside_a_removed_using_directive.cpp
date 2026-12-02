// cppinput: a lambda's parameters and locals are its own where a source file's using-directive that goes finds names
// of theirs too: `double Area;` declared in a lambda and given to a `double&` stays the local, and so does a
// parameter `Perimeter`. Until 2026-12-02 both were written UE::Geometry's, the enumerators: an error for the first,
// a silent wrong value wherever the types allow it, `Perimeter * 10` as 10 (Unreal's GeometryCore: MeshNormals.cpp).
#include "fit.h"

using namespace UE::Geometry;

int main()
{
	double Total = 0;
	auto Add = [&](double Width, double Height)
	{
		double Area;
		double Perimeter = Measure(Width, Height, Area);
		Total += Area + Perimeter;
	};
	Add(2, 3);
	auto Scale = [](double Perimeter) { return Perimeter * 10; };
	// area 6 and perimeter 10, and 1.5 * 10 (the enumerators would give 0 + 1 and 1 * 10)
	return Total == 16 && Scale(1.5) == 15 ? 0 : 1;
}
