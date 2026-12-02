// cppinput: a source file's using-directive outside any block goes (kpp has no translation units: it would open the
// namespace in every file), and each name it finds is written qualified by the namespace it names: one the parser reads
// after an operator (`Scale * PerpCW(V)`, `Valid && DistanceSquared(A, B)`, not a declaration `T* f(...)`), one the
// namespace's own directive finds (UE::Math's TVector2 through UE::Geometry's `using namespace UE::Math;`, as C++
// finds it, [namespace.udir] 4) and a namespace inside it (`VectorUtil::Two()`). Until 2026-12-02 those three stayed
// as written, "not declared" (Unreal's GeometryCore: PolygonEdgeMeshGenerator, MeshSurfacePointSampling,
// PriorityOrderPoints, MeshMeshCut).
#include "geometry.h"

using namespace UE::Geometry;

namespace Local
{
	double Find(const TVector2<double>& P, double Scale, bool Valid)
	{
		const TVector2<double> C = P + Scale * PerpCW(P);
		auto Close = [&](double Limit) { return Valid && DistanceSquared(P, C) < Limit; };
		return C.X + C.Y + VectorUtil::Two() + (Close(30.0) ? 1 : 0);
	}
}

int main()
{
	const TVector2<double> P(1.0, 2.0);
	// C = (1, 2) + 2 * (2, -1) = (5, 0); DistanceSquared(P, C) = 16 + 4 = 20 < 30
	return Local::Find(P, 2.0, true) == 8.0 ? 0 : 1;
}
