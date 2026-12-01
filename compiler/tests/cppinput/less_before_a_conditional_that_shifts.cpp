// cppinput: a conditional whose condition is a `<` comparison and whose operands shift (OpenTTD's landscape.cpp:
// `return x + y < (int)TILE_SIZE ? (TILE_SIZE - x - y) >> 1 : (1 + x + y - TILE_SIZE) >> 1;`): kpp would read
// `y<...` to the `>>` as a template-id's arguments, a parse error, so the comparison is written in parentheses
static const unsigned TILE_SIZE = 16;

unsigned half(unsigned x, unsigned y)
{
  return x + y < (int)TILE_SIZE ? (TILE_SIZE - x - y) >> 1 : (1 + x + y - TILE_SIZE) >> 1;
}

int main()
{
  int a = 3, b = 5;
  int c = a < b ? b >> 1 : a >> 1;
  return half(2, 4) == 5 && half(10, 10) == 2 && c == 2 ? 0 : 1;
}
