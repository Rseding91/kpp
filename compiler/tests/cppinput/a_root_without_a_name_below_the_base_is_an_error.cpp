// cppinput: a root written with a separator at its end (or `.`) has no name, and below --convert-base it is an error of
// the conversion: the base finds a root's path by its name, so its files would be written below the output's top, not at
// the root's path. Before, they were, silently (the second root's other.cpp as other.kpp, not in/other.kpp). The second
// root, with its separator, and the base (.options):
//   a_root_without_a_name_below_the_base_is_an_error.roots/in/
//   a_root_without_a_name_below_the_base_is_an_error.roots
int main()
{
  return 0;
}
