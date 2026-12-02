// An object-like macro whose text names a value that may vary, a variable that is no constant, a member or a parameter, is
// written out at its uses, as the preprocessor writes it: a constant of it read the value once, when the program started.
// `#define CURRENT (counter)` was `const auto CURRENT = (counter);`, 0 where C++ reads 5, silently. Squirrel's
// sqlexer.cpp (OpenTTD's): `#define CUR_CHAR (_currdata)`, the lexer's current character, a member ("'_currdata' is not
// declared" at the constant). A macro naming only constants stays a constant.
int counter = 0;
int values[4] = {1, 2, 3, 4};
int* cursor = values;
static const int LIMIT = 4;

#define CURRENT (counter)
#define CURSOR_VALUE (*cursor)
#define TWICE (counter * 2)
#define FIXED (LIMIT * 2)

struct Lexer
{
  int currentChar = 0;
  int next(int c);
};

#define CUR_CHAR (currentChar)

int Lexer::next(int c)
{
  currentChar = c;
  return CUR_CHAR + 1;
}

#define SCALED (factor * 3)

int scale(int factor)
{
  return SCALED;
}

int main()
{
  counter = 5;
  ++cursor;
  Lexer lexer;
  return CURRENT == 5 && CURSOR_VALUE == 2 && TWICE == 10 && FIXED == 8 && lexer.next(7) == 8 && scale(2) == 6 ? 0 : 1;
}
