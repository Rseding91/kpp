// cppinput: a function's default argument that declarations in two files give differently, or that a declaration
// gives otherwise than the definition in another file, is an error of the conversion: C++ gives each file's calls
// the default its own declaration says (Scaled(5) is 10 here and 15 in the other file, Offset(1) 2 here and 5
// there), and kpp's one function has one. The conversion carried both of Scaled's (`int by = 2 = 3`, an error only
// later) and kept Offset's definition's 1 for the other file's call too, silently (the other file,
// default_arguments_two_files_declare_differently_are_an_error.files/other.cpp, is converted beside this file;
// .errors has the errors)
int Scaled(int x, int by = 2);

int Scaled(int x, int by)
{
  return x * by;
}

int Offset(int x, int by = 1)
{
  return x + by;
}

int Other();

int main()
{
  return Scaled(5) == 10 && Offset(1) == 2 && Other() == 15 + 5 ? 0 : 1;
}
