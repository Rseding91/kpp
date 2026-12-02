// cppinput: out-of-line definitions after a source file's using-directive that goes (as in
// names_a_removed_using_directive_finds): a converting constructor's and a conversion's `implicit` before the namespace
// their name is qualified with (`implicit UE::Geometry::FMesh::FMesh(i32 InFlags)`), a destructor's name after its
// class as it is (`UE::Geometry::FMesh::~FMesh()`), the return type before a qualified name qualified as well
// (`EMeshResult UE::Geometry::FMesh::Collapse(...)`, `TAttributeBase<T>* TAttribute<T>::MakeCopy()`: C++ looks it up
// outside the class) and the class's own alias in the parameters as it is (FMesh's FEdgeSplitInfo, not UE::Geometry's).
// Until 2026-12-02 each was written otherwise (Unreal's GeometryCore: DynamicMesh3, DynamicMesh3_Edits,
// DynamicBoneAttribute, FlatTriangulationMeshGenerator, UniqueIndexSet).
#include "mesh.h"

using namespace UE::Geometry;

int Destroyed = 0;

FMesh::FMesh(int InFlags) : Flags(InFlags) {}

FMesh::~FMesh() { Destroyed += Flags; }

FMesh::operator int() const { return Flags * 10; }

EMeshResult FMesh::Split(FEdgeSplitInfo& Info)
{
	Info.B = Flags;
	return EMeshResult::Ok;
}

EMeshResult UE::Geometry::FMesh::Collapse(int V) const { return V == Flags ? EMeshResult::Ok : EMeshResult::Failed; }

template<typename T>
TAttributeBase<T>* TAttribute<T>::MakeCopy() const { return new TAttribute<T>(Stored + 1); }

int main()
{
	bool Right = false;
	{
		FMesh Mesh(3);
		MeshInfo::FEdgeSplitInfo Info;
		TAttribute<int> Attribute(4);
		TAttributeBase<int>* Copy = Attribute.MakeCopy();
		int Converted = Mesh;
		Right = Mesh.Split(Info) == EMeshResult::Ok && Info.B == 3 && Mesh.Collapse(3) == EMeshResult::Ok && Copy->Value() == 5 && Converted == 30;
		delete Copy;
	}
	return Right && Destroyed == 3 ? 0 : 1;
}
