/* GCC's __builtin_constant_p in a header's inline functions, as macOS's libkern/_OSByteOrder.h writes its byte swaps
 * (OSSwapInt16(x), which CoreFoundation's inline CFSwapInt16BigToHost calls): a constant's swap computed by the
 * expression, another value's by the inline function, the two ways to one value. */
#include <stdint.h>

static inline uint16_t spec_swap16(uint16_t data)
{
  return (uint16_t)(data << 8 | data >> 8);
}

#define SPEC_CONSTANT_SWAP16(x) ((uint16_t)((((uint16_t)(x) & 0xff00U) >> 8) | (((uint16_t)(x) & 0x00ffU) << 8)))
#define SPEC_SWAP16(x) ((uint16_t)(__builtin_constant_p(x) ? SPEC_CONSTANT_SWAP16(x) : spec_swap16(x)))

static inline uint16_t spec_big_to_host16(uint16_t value)
{
  return SPEC_SWAP16(value);
}

static inline int spec_parameter_is_constant(int value)
{
  return __builtin_constant_p(value);
}
