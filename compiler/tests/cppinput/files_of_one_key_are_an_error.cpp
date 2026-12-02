// cppinput: two files of one key, below two roots of one name, are an error of the conversion: a converted file is
// written at its key, its root's name and its path below it, by which its overrides are found, so the two would be one
// output. Before, the two were converted into one file, silently. The second root, named in as this case's is, whose
// file has this one's name (.options):
//   files_of_one_key_are_an_error.roots/in
int main()
{
  return 0;
}
