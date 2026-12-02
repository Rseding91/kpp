// Unreal GeometryCore's shapes: a class's alias of another namespace's struct beside UE::Geometry's own struct of the
// name (DynamicMesh3.h's FEdgeSplitInfo, AdaptiveTessellator.h's), a result enumeration, a converting constructor and
// conversion, a template's member that returns its base (DynamicBoneAttribute.h's MakeCopy).
namespace UE
{
namespace Geometry
{
enum class EMeshResult
{
	Ok,
	Failed
};

struct FEdgeSplitInfo
{
	int A = 0;
};

template<typename T>
class TAttributeBase
{
public:
	virtual ~TAttributeBase() {}
	virtual T Value() const = 0;
};

template<typename T>
class TAttribute : public TAttributeBase<T>
{
public:
	TAttribute(T In) : Stored(In) {}
	TAttributeBase<T>* MakeCopy() const;
	T Value() const override { return Stored; }
	T Stored;
};
}
}

namespace MeshInfo
{
struct FEdgeSplitInfo
{
	int B = 0;
};
}

namespace UE
{
namespace Geometry
{
class FMesh
{
public:
	using FEdgeSplitInfo = MeshInfo::FEdgeSplitInfo;
	FMesh(int InFlags);
	~FMesh();
	operator int() const;
	EMeshResult Split(FEdgeSplitInfo& Info);
	EMeshResult Collapse(int V) const;
	int Flags = 0;
};
}
}
