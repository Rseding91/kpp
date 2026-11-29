// cppinput: a C cast to a type named by an identifier, of a parenthesized expression followed by `->`, `.`, `[`, `(` or `++`:
// C++ casts the whole postfix expression (Unreal's TraceLog Codec.cpp, from lz4:
// `return (char *)(uptrval)((LZ4_stream_t*)state)->internal_donotuse.dictionary;`)
#include <stddef.h>

typedef unsigned long long Address;
typedef unsigned short Short;

namespace Sizes
{
  typedef unsigned char Small;
}

struct Internal
{
  char* dictionary;
  int sizes[2];

  int first() const { return sizes[0]; }
};

struct Stream
{
  Internal internal;

  const Internal& get() const { return internal; }
};

int secondSize(const Stream& stream)
{
  return stream.internal.sizes[1];
}

Stream* streamOf(void* state)
{
  return (Stream*)state;
}

int main()
{
  char text[] = "abc";
  Stream stream = {{text, {3, 4}}};
  void* state = &stream;
  char* dictionary = (char*)(Address)((Stream*)state)->internal.dictionary;
  Short size = (Short)(stream).internal.sizes[1];
  Short called = (Short)(secondSize)(stream);
  Short first = (Short)(stream).get().first();
  Sizes::Small small = (Sizes::Small)(stream).internal.sizes[0];
  size_t wide = (size_t)(stream).internal.sizes[1];
  int count = 5;
  Short before = (Short)(count)++;
  // (no cast: a parenthesized function's call, casts one after another)
  Short same = (Short)(Short)(stream.internal.sizes[0]);
  int viaCall = (streamOf)(state)->internal.sizes[1];
  return dictionary == text && size == 4 && called == 4 && first == 3 && small == 3 && wide == 4 && same == 3 && viaCall == 4 &&
         before == 5 && count == 6 ? 0 : 1;
}
