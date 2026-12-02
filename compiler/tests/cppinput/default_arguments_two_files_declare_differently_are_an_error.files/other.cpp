// the other file of default_arguments_two_files_declare_differently_are_an_error.cpp, whose declarations give other
// defaults
int Scaled(int x, int by = 3);
int Offset(int x, int by = 4);

int Other()
{
  return Scaled(5) + Offset(1);
}
