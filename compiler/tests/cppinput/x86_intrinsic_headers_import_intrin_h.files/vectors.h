#include <emmintrin.h>

// The sum of a vector's four lanes, with SSE2's operations.
inline int Sum(__m128i v)
{
	__m128i lanes[1];
	_mm_store_si128(&lanes[0], v);
	const int *values = (const int *)&lanes[0];
	return values[0] + values[1] + values[2] + values[3];
}
