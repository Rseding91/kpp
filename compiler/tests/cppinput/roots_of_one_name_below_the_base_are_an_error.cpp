// cppinput: two roots of one name, one of them below --convert-base, are an error of the conversion: the base finds a
// root's path by its name, so the files of one would be written below the other's path. Before, the conversion took
// the last root's path for both, silently (Unreal's TargetPlatform/Public and DerivedDataCache/Public: every file of
// one written below the other's directory). The second root, named in as this case's is, and the base (.options):
//   roots_of_one_name_below_the_base_are_an_error.roots/other/in
//   roots_of_one_name_below_the_base_are_an_error.roots
int main()
{
  return 0;
}
