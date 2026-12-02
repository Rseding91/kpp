#pragma once

// Unreal's GeometryCore: an unscoped enumeration of UE::Geometry (FitOrientedBox2.h's EBox2FitCriteria), whose
// enumerators a source file's locals of their names hide (MeshNormals.cpp's `double Area;` in a lambda)
namespace UE
{
namespace Geometry
{
enum EBox2FitCriteria
{
	Area,
	Perimeter
};

inline double Measure(double Width, double Height, double& OutArea)
{
	OutArea = Width * Height;
	return 2 * (Width + Height);
}
}
}
