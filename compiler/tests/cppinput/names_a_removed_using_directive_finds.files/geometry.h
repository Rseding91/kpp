#pragma once

// Unreal's GeometryCore: UE::Math's vector, and UE::Geometry, which opens UE::Math with a using-directive of its own
// (in each header that reopens it) and has a namespace of helpers inside
namespace UE
{
namespace Math
{
template <typename T>
struct TVector2
{
	T X;
	T Y;

	TVector2(T InX, T InY) : X(InX), Y(InY) {}

	TVector2 operator+(const TVector2& Other) const { return TVector2(X + Other.X, Y + Other.Y); }
};

template <typename T>
TVector2<T> operator*(T Scale, const TVector2<T>& V)
{
	return TVector2<T>(Scale * V.X, Scale * V.Y);
}
}
}

namespace UE
{
namespace Geometry
{
using namespace UE::Math;

template <typename T>
constexpr TVector2<T> PerpCW(const TVector2<T>& V)
{
	return TVector2<T>(V.Y, -V.X);
}

template <typename T>
T DistanceSquared(const TVector2<T>& A, const TVector2<T>& B)
{
	return (A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y);
}

namespace VectorUtil
{
inline int Two() { return 2; }
}
}
}

namespace UE
{
namespace Geometry
{
using namespace UE::Math;
}
}
