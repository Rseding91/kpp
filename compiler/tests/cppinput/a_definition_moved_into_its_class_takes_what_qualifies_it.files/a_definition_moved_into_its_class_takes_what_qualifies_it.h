#pragma once

// Unreal's GeometryCore: a class of UE::Geometry declared in a header whose source file of the same name defines its
// members (Private/Parameterization's UVSpaceAllocator.h and UVSpaceAllocator.cpp)
namespace UE
{
namespace Geometry
{
class FAllocator
{
public:
	FAllocator(int InWidth);
	FAllocator& operator=(const FAllocator& Other);
	int Width = 0;
};
}
}
