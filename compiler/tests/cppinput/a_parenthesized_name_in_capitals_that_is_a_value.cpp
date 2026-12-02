// cppinput: a parenthesized name in capitals before `*`, `&` or `-` that C++ finds as a value, a local's or a constant's:
// a product, a bitwise and or a difference as written (Unreal's GridBoxMeshGenerator.h: `FaceUVStartInd + D1 + (D0) *
// N[D[1][Dim]]`, D0 a loop's variable). The converter takes such a name for a C type's elsewhere and parenthesizes what
// follows, a cast in kpp (`(DWORD)*P` is `(DWORD)(*P)`, the Windows typedefs); until 2026-12-02 it did so here too, and
// `(D0)(* N[1])` called D0.

typedef unsigned long DWORD;

const int SCALE = 3;
const int MASK = 6;

int Product(const int* N)
{
	int Total = 0;
	for (int D0 = 1; D0 < 3; D0++)
		Total += (D0) * N[1];
	return Total;
}

int Scaled(int Count) { return (SCALE) * Count; }

int Masked(int Bits) { return (MASK) & Bits; }

int Before(int N) { return (N) - 1; }

unsigned long Read(const unsigned long* P) { return (DWORD)*P; }

int main()
{
	int N[2] = { 5, 7 };
	unsigned long Value = 9;
	return Product(N) == 21 && Scaled(4) == 12 && Masked(5) == 4 && Before(8) == 7 && Read(&Value) == 9 ? 0 : 1;
}
