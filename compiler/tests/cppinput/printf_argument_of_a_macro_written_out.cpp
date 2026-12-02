// A printf whose 64-bit conversion (%zu) takes a macro written out at its uses: the pieces it becomes hold the macro's
// text, as the preprocessor writes it there. The argument was the token as it stood, `usize(SIZE_LIMIT)`, where the
// cast widenFormatArguments had written around it went ("'SIZE_LIMIT' is not declared").
#include <cstddef>
#include <cstdio>

static const int LIMIT = 4;
size_t used = 0;

#define SIZE_LIMIT (size_t(LIMIT) + sizeof(int))
#define USED (used)

int main()
{
  used = 5;
  printf("%zu of %zu\n", USED, SIZE_LIMIT);
  return USED == 5 && SIZE_LIMIT == 8 ? 0 : 1;
}
